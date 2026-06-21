#include "epoll.hpp"

#include <cerrno>
#include <fcntl.h>
#include <system_error>

EpollScheduler* EpollScheduler::current_scheduler = nullptr;

void trampoline(Fiber *fiber);
extern "C" void fb();

extern "C" void fr(Fiber *f) {
    trampoline(f);
}

extern "C" __attribute__((naked)) void fb() {
    asm volatile("pop %rdi\n"
                 "jmp fr\n");
}

void trampoline(Fiber *fiber) {
    try {
        (*fiber)();
    } catch (...) {
        EpollScheduler::current_scheduler->sched_context.exception = std::current_exception();
    }

    EpollScheduler::current_scheduler->sched_context.switch_context(Action{Action::STOP});
    __builtin_unreachable();
}

void schedule(Fiber fiber) {
    if (!EpollScheduler::current_scheduler) {
        throw std::runtime_error("Global scheduler is empty");
    }
    EpollScheduler::current_scheduler->schedule(std::move(fiber));
}

void yield() {
    if (!EpollScheduler::current_scheduler) {
        throw std::runtime_error("Global scheduler is empty");
    }
    EpollScheduler::current_scheduler->yield({});
}

void scheduler_run(EpollScheduler &sched) {
    if (EpollScheduler::current_scheduler) {
        throw std::runtime_error("Global scheduler is not empty");
    }

    EpollScheduler::current_scheduler = &sched;

    try {
        EpollScheduler::current_scheduler->run();
    } catch (...) {
        EpollScheduler::current_scheduler = nullptr;
        throw;
    }

    EpollScheduler::current_scheduler = nullptr;
}

Context FiberScheduler::create_context_from_fiber(Fiber fiber) {
    Context c(std::move(fiber));

    auto sp = reinterpret_cast<intptr_t>(c.stack.ptr) + StackPool::STACK_SIZE;
    sp &= ~static_cast<intptr_t>(15);
    sp -= 16;

    *reinterpret_cast<Fiber **>(sp) = c.fiber.get();

    c.rsp = sp;
    c.rip = reinterpret_cast<intptr_t>(&fb);

    return c;
}

YieldData FiberScheduler::yield(YieldData data) {
    auto a = EpollScheduler::current_scheduler->sched_context.switch_context(Action{Action::SCHED, data});

    if (a.action == Action::THROW) {
        auto e = EpollScheduler::current_scheduler->sched_context.exception;
        EpollScheduler::current_scheduler->sched_context.exception = nullptr;
        std::rethrow_exception(e);
    }

    return a.user_data;
}

void FiberScheduler::run_one() {
    sched_context = std::move(queue.front());
    queue.pop();

    Action a{sched_context.exception ? Action::THROW : Action::START, sched_context.yield_data};
    sched_context.yield_data = {};

    auto r = sched_context.switch_context(a);

    if (r.action == Action::SCHED && sched_context.inspector) {
        auto i = std::move(sched_context.inspector);
        sched_context.inspector.reset();
        (*i)(r, sched_context);
    }

    if (sched_context.exception) {
        auto e = sched_context.exception;
        sched_context.exception = nullptr;
        std::rethrow_exception(e);
    }

    if (r.action == Action::SCHED) {
        schedule(std::move(sched_context));
    }
}

static void nb(int fd) {
    auto f = fcntl(fd, F_GETFL, 0);
    if (f >= 0) {
        fcntl(fd, F_SETFL, f | O_NONBLOCK);
    }
}

void EpollScheduler::await_read(Context context, YieldData data) {
    auto fd = static_cast<ReadData *>(data.ptr)->fd;

    nb(fd);

    auto &e = wait_list[fd];
    auto add = !e.in && !e.out;

    e.in.emplace(Node{std::move(context), fd, data, &EpollScheduler::do_read});

    epoll_event ev{};
    ev.data.fd = fd;
    ev.events = EPOLLERR | EPOLLHUP | EPOLLRDHUP;

    if (e.in) {
        ev.events |= EPOLLIN;
    }
    if (e.out) {
        ev.events |= EPOLLOUT;
    }

    if (epoll_ctl(epoll_fd, add ? EPOLL_CTL_ADD : EPOLL_CTL_MOD, fd, &ev) < 0) {
        throw std::system_error(errno, std::generic_category());
    }
}

void EpollScheduler::do_read(Node node) {
    auto d = static_cast<ReadData *>(node.data.ptr);
    auto r = ::read(d->fd, d->data, d->size);

    if (r < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            await_read(std::move(node.context), node.data);
            return;
        }

        node.context.exception = std::make_exception_ptr(std::system_error(errno, std::generic_category()));
    } else {
        node.context.yield_data.ss = r;
    }

    schedule(std::move(node.context));
}

void EpollScheduler::await_write(Context context, YieldData data) {
    auto fd = static_cast<WriteData *>(data.ptr)->fd;

    nb(fd);

    auto &e = wait_list[fd];
    auto add = !e.in && !e.out;

    e.out.emplace(Node{std::move(context), fd, data, &EpollScheduler::do_write});

    epoll_event ev{};
    ev.data.fd = fd;
    ev.events = EPOLLERR | EPOLLHUP | EPOLLRDHUP;

    if (e.in) {
        ev.events |= EPOLLIN;
    }
    if (e.out) {
        ev.events |= EPOLLOUT;
    }

    if (epoll_ctl(epoll_fd, add ? EPOLL_CTL_ADD : EPOLL_CTL_MOD, fd, &ev) < 0) {
        throw std::system_error(errno, std::generic_category());
    }
}

void EpollScheduler::do_write(Node node) {
    auto d = static_cast<WriteData *>(node.data.ptr);
    auto r = ::send(d->fd, d->data, d->size, MSG_NOSIGNAL);

    if (r < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            await_write(std::move(node.context), node.data);
            return;
        }

        node.context.exception = std::make_exception_ptr(std::system_error(errno, std::generic_category()));
    } else {
        node.context.yield_data.ss = r;
    }

    schedule(std::move(node.context));
}

void EpollScheduler::await_accept(Context context, YieldData data) {
    auto fd = static_cast<AcceptData *>(data.ptr)->fd;

    nb(fd);

    auto &e = wait_list[fd];
    auto add = !e.in && !e.out;

    e.in.emplace(Node{std::move(context), fd, data, &EpollScheduler::do_accept});

    epoll_event ev{};
    ev.data.fd = fd;
    ev.events = EPOLLERR | EPOLLHUP | EPOLLRDHUP;

    if (e.in) {
        ev.events |= EPOLLIN;
    }
    if (e.out) {
        ev.events |= EPOLLOUT;
    }

    if (epoll_ctl(epoll_fd, add ? EPOLL_CTL_ADD : EPOLL_CTL_MOD, fd, &ev) < 0) {
        throw std::system_error(errno, std::generic_category());
    }
}

void EpollScheduler::do_accept(Node node) {
    auto d = static_cast<AcceptData *>(node.data.ptr);
    auto r = ::accept(d->fd, d->addr, d->addrlen);

    if (r < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            await_accept(std::move(node.context), node.data);
            return;
        }

        node.context.exception = std::make_exception_ptr(std::system_error(errno, std::generic_category()));
    } else {
        node.context.yield_data.i = r;
    }

    schedule(std::move(node.context));
}

void EpollScheduler::do_error(Node node) {
    node.context.exception = std::make_exception_ptr(std::system_error(EIO, std::generic_category()));
    schedule(std::move(node.context));
}

void EpollScheduler::run() {
    while (true) {
        while (!empty()) {
            run_one();
        }

        if (wait_list.empty()) {
            break;
        }

        epoll_event evs[64];
        auto n = epoll_wait(epoll_fd, evs, 64, -1);

        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }

            throw std::system_error(errno, std::generic_category());
        }

        for (int i = 0; i != n; ++i) {
            auto fd = evs[i].data.fd;
            auto it = wait_list.find(fd);

            if (it == wait_list.end()) {
                continue;
            }

            std::optional<Node> in;
            std::optional<Node> out;

            auto e = evs[i].events;
            auto er = e & EPOLLERR;
            auto rd = e & (EPOLLIN | EPOLLHUP | EPOLLRDHUP);
            auto wr = e & (EPOLLOUT | EPOLLHUP | EPOLLRDHUP);

            if ((er || rd) && it->second.in) {
                in = std::move(it->second.in);
                it->second.in.reset();
            }

            if ((er || wr) && it->second.out) {
                out = std::move(it->second.out);
                it->second.out.reset();
            }

            if (!it->second.in && !it->second.out) {
                epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, nullptr);
                wait_list.erase(it);
            } else {
                epoll_event ev{};
                ev.data.fd = fd;
                ev.events = EPOLLERR | EPOLLHUP | EPOLLRDHUP;

                if (it->second.in) {
                    ev.events |= EPOLLIN;
                }
                if (it->second.out) {
                    ev.events |= EPOLLOUT;
                }

                epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &ev);
            }

            if (in) {
                if (er) {
                    do_error(std::move(*in));
                } else {
                    (this->*in->callback)(std::move(*in));
                }
            }

            if (out) {
                if (er) {
                    do_error(std::move(*out));
                } else {
                    (this->*out->callback)(std::move(*out));
                }
            }
        }
    }
}