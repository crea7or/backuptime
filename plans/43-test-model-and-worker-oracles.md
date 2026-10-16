# Plan 43: strengthen model and worker test oracles

Status: complete.

Review findings: action/event/folder clone and persistence checks mostly compare
serialized output with itself, allowing paired omissions in Save and Load to
pass. Folder and event negative-load checks do not compare the entire live state.
The worker destruction test releases its gate as soon as execution starts, so a
worker can finish before destruction even starts, exercising an already completed worker.

Add independent expected getter values for configured action/event/folder fields,
including nested filters and custom-folder configuration; check complete state
after rejected loads and unaffected candidates. Retain an active worker until
container destruction begins, with bounded waits and unwind cleanup. Container
destruction joins; cancellation belongs to CancelAll/Core shutdown and is tested
separately. An initial implicit-cancellation assertion was rejected against this
contract instead of changing production to satisfy an incorrect oracle.
Validate focused and full Debug/Release, repeat lifecycle tests, check formatting,
and make a lowercase commit after completion.

Action/event/folder clones and loaded objects now have independent expected field
checks, including Unicode, nondefault policies/progress, nested filters and custom
registry configuration. Rejected folder/event-container loads compare full saved
state. Timer setup now assigns its test description after SetActivationTime,
which deliberately formats that description. The worker gate releases only after
the destructor entry is observed and checks completion/snapshot release in order.
Signal lifetime and release-on-unwind remain scoped around the owning container.

Validation: full v143 x64 Debug/Release passed (build/p43-{debug,release}.log).
The final signal-lifetime adjustment passed a focused Debug rebuild and ten serial
scheduling repetitions per configuration (build/p43-*-repeat-*.log). Formatting
passes all 264 tracked C/C++ files. No production behavior changed.

Commit: strengthen model assertions and worker lifetime tests.
