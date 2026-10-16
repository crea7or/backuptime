# Application feature coverage inventory

This is a source/help/resource audit, not a measured line-coverage percentage.
Assertions cover application decisions; external effects remain separate runtime
qualification. Active feature groups and executable evidence:

| Feature | Tests / work |
| --- | --- |
| Nine actions and failure chain | action_tests.cpp; regression.cpp TestActionFailureChain |
| Time/device events; passive system placeholder | event_tests.cpp |
| Schedule/job models, editing, admission, cancellation/lifetime | scheduling_tests.cpp |
| Normal/dynamic/custom folders and filters | folder_tests.cpp; TestCustomPaths, TestFullBackupIntervals |
| Guarded traversal/copy/Sync/delete, identity/cancellation/limits | regression.cpp TestSafeTraversal through TestSyncPruningSafety and native API groups |
| Archive adapter/output safety | TestArchiveIsolation, TestAtomicArchivePublication, TestCommittedPublication |
| JSON persistence and failed-load recovery | TestPersistence, TestOwnedPersistence, TestCommittedPublication |
| Updater workers, HTTP memory/disk transfer, update prompt | TestUpdaterAndHttp, TestStreams; application_tests.cpp TestUpdateAndAbout; external server/install not qualified |
| UTF-16 rich text and memory streams | TestStreams, TestUiAndActions |
| Language lookup/index/parser/presentation | TestLanguage; service_tests.cpp TestLanguagePresentation |
| System/interface/window settings and autorun decisions | service_tests.cpp TestSettings |
| Messages/icons/list synchronization and window observers | service_tests.cpp TestMessages |
| Shared conversion/path/time/size/file utilities | TestWindowsUtilities; service_tests.cpp TestUtilities |
| Action/event/folder/filter/settings/schedule editors, add-entry/message UI | editor_tests.cpp; existing hidden time/Sync/schedule cases in TestUiAndActions/TestSyncOptionsAndEditing |
| Startup/catalog/runtime folders and process-instance ownership | application_tests.cpp TestStartup; regression.cpp TestCoreShutdown |
| Main-window tabs, selection, run/run-all, timer/device dispatch, shutdown | application_tests.cpp TestMainWindow |
| Tray working/idle/restart/removal, minimize/show commands, About | TestMainWindow / TestUpdateAndAbout through host boundaries |
| Help routes and packaged source topics | scripts/check-resources.ps1; TestMainWindow help routing |
| Browser/native pickers, actual power/audio/process execution, visible startup/OS registration | application decisions covered above and in action/editor suites; actual OS interaction needs manual qualification |

Unbuilt CEMailSlot/CEFilesList and commented FTP/send-message/import/export stubs
are not active app features. Third-party MFC/button/7-Zip internals are covered at
application boundaries, not exhaustively unit tested as vendor implementations.

Plans 38-41 closed the gaps identified by this feature audit. The added suites
contain 294 folder/filter, 40 service, 33 editor and 25 application scenarios.
This does not establish 100% statement/branch coverage. Window painting/layout,
COM/rich-edit bootstrap on other Windows versions, physical device registration,
Explorer/browser/help execution, real network/update installation, the native
archive DLL and other filesystem providers still require runtime qualification.
The hidden main-window fixture binds real controls but substitutes host startup
(tray/device registration, initial visibility) to keep test runs noninteractive.
