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
| Updater workers and HTTP response handling | TestUpdaterAndHttp, TestStreams; external server/download/install not qualified |
| UTF-16 rich text and memory streams | TestStreams, TestUiAndActions |
| Language lookup/index/parser/presentation | TestLanguage; service_tests.cpp TestLanguagePresentation |
| System/interface/window settings and autorun decisions | service_tests.cpp TestSettings |
| Messages/icons/list synchronization and window observers | service_tests.cpp TestMessages |
| Shared conversion/path/time/size/file utilities | TestWindowsUtilities; service_tests.cpp TestUtilities |
| Action/event/folder/filter/settings/schedule editors, add-entry/message UI | editor_tests.cpp; existing hidden time/Sync/schedule cases in TestUiAndActions/TestSyncOptionsAndEditing |
| Startup/catalog/runtime/main window tabs/commands/dispatch/shutdown | plan 41 |
| Help/about/tray/browser/native pickers and actual power/audio/process execution | application routing assertions where practical; actual OS interaction needs manual qualification |

Unbuilt CEMailSlot/CEFilesList and commented FTP/send-message/import/export stubs
are not active app features. Third-party MFC/button/7-Zip internals are covered at
application boundaries, not exhaustively unit tested as vendor implementations.
