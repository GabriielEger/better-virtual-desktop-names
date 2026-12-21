#include <array>
#include <atomic>
#include <type_traits>

namespace tv3 {
struct Registry { ~Registry() {} };
struct ThreadState { ~ThreadState() {} };
struct WorkGate { std::atomic<unsigned> state{0}; };
using Fn = void (*)();
constexpr std::size_t slots = 5;
[[maybe_unused]] static Registry* registry = nullptr;
[[maybe_unused]] static thread_local ThreadState* local = nullptr;
[[maybe_unused]] static WorkGate workGate;
[[maybe_unused]] static std::array<Fn, slots> rootGet{}, rootPut{}, rootGetHooks{}, rootPutHooks{};
[[maybe_unused]] static thread_local bool inside{};
[[maybe_unused]] static thread_local unsigned showThreadEpoch{}, sourceTraceEpoch{}, sourceTraceCount{};
[[maybe_unused]] static thread_local unsigned long long lastWindowTry{};
[[maybe_unused]] static std::atomic<unsigned> discoveryErrors{}, generation{}, discovered{}, appliedErrors{}, rootHits{}, rootTraces{}, wakeTraces{}, scrollTraces{}, scrollMoveTraces{}, sessionEpoch{};
[[maybe_unused]] static std::atomic<bool> stopping{}, nativeReady{}, scrollEnabled{}, bootstrapDone{};
[[maybe_unused]] static std::atomic<unsigned long long> sessionUntil{}, lastBegin{};
[[maybe_unused]] static double eps{};
[[maybe_unused]] static void* endpointInstance{};
[[maybe_unused]] static unsigned short endpointAtom{};
[[maybe_unused]] static void* bootstrapStop{};
[[maybe_unused]] static void* bootstrapThread{};
[[maybe_unused]] static void* xamlReference{};
[[maybe_unused]] static void* hostReference{};
[[maybe_unused]] static Fn showTask{}, showGaming{}, showSwitcher{};
[[maybe_unused]] static void* switcherCallerModule{};
[[maybe_unused]] static unsigned recoveryMessage{};
[[maybe_unused]] static std::atomic<ThreadState*> recoveryRequest{};
[[maybe_unused]] static std::atomic<void*> recoveryTarget{};
[[maybe_unused]] static thread_local unsigned endpointDepth{}, recoveryDepth{};
}  // namespace tv3

#include "../src/ProcessShutdownAudit.inc"

int main() { return 0; }
