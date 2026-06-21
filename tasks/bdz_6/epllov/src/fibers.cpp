#include "fibers.hpp"

StackPool stack_pool;

Context::Context(Fiber fiber)
        : fiber(std::make_unique<Fiber>(std::move(fiber))),
          stack(stack_pool.alloc()),
          rsp(reinterpret_cast<intptr_t>(stack.ptr) + StackPool::STACK_SIZE) {
}

Action Context::switch_context(Action action) {
    static thread_local Action a;
    a = action;

    auto *ripp = &rip;
    auto *rspp = &rsp;

    asm volatile("pushq %%rbp\n"
                 "pushq %%rbx\n"
                 "pushq %%r12\n"
                 "pushq %%r13\n"
                 "pushq %%r14\n"
                 "pushq %%r15\n"
                 "leaq 1f(%%rip), %%rax\n"
                 "movq %%rsp, %%rcx\n"
                 "xchgq %%rax, (%0)\n"
                 "xchgq %%rcx, (%1)\n"
                 "movq %%rcx, %%rsp\n"
                 "jmp *%%rax\n"
                 "1:\n"
                 "popq %%r15\n"
                 "popq %%r14\n"
                 "popq %%r13\n"
                 "popq %%r12\n"
                 "popq %%rbx\n"
                 "popq %%rbp\n"
            :
            : "r"(ripp), "r"(rspp)
            : "rax", "rcx", "memory", "cc");

    return a;
}