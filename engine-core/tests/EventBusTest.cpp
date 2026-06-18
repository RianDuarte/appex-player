#include "engine-core/EventBus.hpp"
#include <cassert>
#include <cstdio>

int main() {
    printf("Testing EventBus...\n");

    appex::EventBus bus;
    int received = 0;

    auto handle = bus.Subscribe(appex::SystemEvent::VM_STATE_CHANGED,
        [&](const appex::Event&) { received++; });

    bus.Publish({ appex::SystemEvent::VM_STATE_CHANGED,
        std::chrono::system_clock::now(), {} });

    assert(received == 1);

    bus.Unsubscribe(handle);
    bus.Publish({ appex::SystemEvent::VM_STATE_CHANGED,
        std::chrono::system_clock::now(), {} });

    assert(received == 1);

    printf("EventBus: PASSED\n");
    return 0;
}
