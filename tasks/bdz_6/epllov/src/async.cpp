#include "async.hpp"

namespace Async {
class AcceptInspector : public Inspector {
public:
    void operator()(Action &act, Context &context) override {
        EpollScheduler::current_scheduler->await_accept(std::move(context), act.user_data);
        act.action = Action::STOP;
    }
};

int accept(int fd, sockaddr *addr, socklen_t *addrlen) {
    if (!EpollScheduler::current_scheduler) {
        throw std::runtime_error("Global scheduler is empty");
    }

    AcceptData d{fd, addr, addrlen};
    YieldData y{};
    y.ptr = &d;

    EpollScheduler::current_scheduler->create_current_fiber_inspector<AcceptInspector>();

    return EpollScheduler::current_scheduler->yield(y).i;
}

class ReadInspector : public Inspector {
public:
    void operator()(Action &act, Context &context) override {
        EpollScheduler::current_scheduler->await_read(std::move(context), act.user_data);
        act.action = Action::STOP;
    }
};

ssize_t read(int fd, char *buf, size_t size) {
    if (!EpollScheduler::current_scheduler) {
        throw std::runtime_error("Global scheduler is empty");
    }

    ReadData d{fd, buf, size};
    YieldData y{};
    y.ptr = &d;

    EpollScheduler::current_scheduler->create_current_fiber_inspector<ReadInspector>();

    return EpollScheduler::current_scheduler->yield(y).ss;
}

class WriteInspector : public Inspector {
public:
    void operator()(Action &act, Context &context) override {
        EpollScheduler::current_scheduler->await_write(std::move(context), act.user_data);
        act.action = Action::STOP;
    }
};

ssize_t write(int fd, const char *buf, size_t size) {
    if (!EpollScheduler::current_scheduler) {
        throw std::runtime_error("Global scheduler is empty");
    }

    WriteData d{fd, buf, size};
    YieldData y{};
    y.ptr = &d;

    EpollScheduler::current_scheduler->create_current_fiber_inspector<WriteInspector>();

    return EpollScheduler::current_scheduler->yield(y).ss;
}
}