# Microsoft Developer Studio Project File - Name="BackUp" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Application" 0x0101

CFG=BackUp - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "BackUp.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "BackUp.mak" CFG="BackUp - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "BackUp - Win32 Release" (based on "Win32 (x86) Application")
!MESSAGE "BackUp - Win32 Debug" (based on "Win32 (x86) Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "BackUp - Win32 Release"

# PROP BASE Use_MFC 6
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 6
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MD /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_AFXDLL" /Yu"stdafx.h" /FD /c
# ADD CPP /nologo /G5 /MD /W4 /GR /GX /O1 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_UNICODE" /D "UNICODE" /D "_AFXDLL" /FR /Yu"stdafx.h" /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x419 /d "NDEBUG" /d "_AFXDLL"
# ADD RSC /l 0x419 /d "NDEBUG" /d "_AFXDLL"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 /nologo /subsystem:windows /machine:I386
# ADD LINK32 Winmm.lib htmlhelp.lib Shlwapi.lib /nologo /entry:"wWinMainCRTStartup" /subsystem:windows /machine:I386
# SUBTRACT LINK32 /pdb:none /nodefaultlib

!ELSEIF  "$(CFG)" == "BackUp - Win32 Debug"

# PROP BASE Use_MFC 6
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 6
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /Yu"stdafx.h" /FD /GZ /c
# ADD CPP /nologo /MDd /W4 /Gm /GR /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_UNICODE" /D "UNICODE" /D "_AFXDLL" /Yu"stdafx.h" /FD /GZ /c
# SUBTRACT CPP /Fr
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x419 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x419 /d "_DEBUG" /d "_AFXDLL"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 /nologo /subsystem:windows /debug /machine:I386 /pdbtype:sept
# ADD LINK32 Winmm.lib htmlhelp.lib Shlwapi.lib /nologo /entry:"wWinMainCRTStartup" /subsystem:windows /debug /machine:I386 /pdbtype:sept

!ENDIF 

# Begin Target

# Name "BackUp - Win32 Release"
# Name "BackUp - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\BackUp.cpp
# End Source File
# Begin Source File

SOURCE=.\BackUpDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\StdAfx.cpp
# ADD CPP /Yc"stdafx.h"
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\BackUp.h
# End Source File
# Begin Source File

SOURCE=.\BackUpDlg.h
# End Source File
# Begin Source File

SOURCE=.\CEMemDC.h
# End Source File
# Begin Source File

SOURCE=.\Definitions.h
# End Source File
# Begin Source File

SOURCE=.\Resource.h
# End Source File
# Begin Source File

SOURCE=.\StdAfx.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# Begin Source File

SOURCE=.\res\Action.ico
# End Source File
# Begin Source File

SOURCE=.\res\Actions.ico
# End Source File
# Begin Source File

SOURCE=.\res\BackUp.ico
# End Source File
# Begin Source File

SOURCE=.\BackUp.rc
# End Source File
# Begin Source File

SOURCE=.\res\BackUp.rc2
# End Source File
# Begin Source File

SOURCE=.\res\backuptime.exe.manifest
# End Source File
# Begin Source File

SOURCE=.\res\error.ico
# End Source File
# Begin Source File

SOURCE=.\res\error_big.ico
# End Source File
# Begin Source File

SOURCE=.\res\event_system.ico
# End Source File
# Begin Source File

SOURCE=.\res\event_time.ico
# End Source File
# Begin Source File

SOURCE=.\res\events.ico
# End Source File
# Begin Source File

SOURCE=.\res\filter.ico
# End Source File
# Begin Source File

SOURCE=.\res\folder.ico
# End Source File
# Begin Source File

SOURCE=.\res\folder_custom.ico
# End Source File
# Begin Source File

SOURCE=.\res\folder_dynamic.ico
# End Source File
# Begin Source File

SOURCE=.\res\ftp_file.ico
# End Source File
# Begin Source File

SOURCE=.\res\ftp_folder.ico
# End Source File
# Begin Source File

SOURCE=.\res\ftp_folder_look.ico
# End Source File
# Begin Source File

SOURCE=.\res\ftp_server.ico
# End Source File
# Begin Source File

SOURCE=.\res\handy.cur
# End Source File
# Begin Source File

SOURCE=.\res\help_small.ico
# End Source File
# Begin Source File

SOURCE=.\res\info.ico
# End Source File
# Begin Source File

SOURCE=.\res\info_big.ico
# End Source File
# Begin Source File

SOURCE=.\res\logotype.bmp
# End Source File
# Begin Source File

SOURCE=.\res\Messages.ico
# End Source File
# Begin Source File

SOURCE=.\res\question.ico
# End Source File
# Begin Source File

SOURCE=.\res\question_big.ico
# End Source File
# Begin Source File

SOURCE=.\res\schedule.ico
# End Source File
# Begin Source File

SOURCE=.\res\schedule_gray.ico
# End Source File
# Begin Source File

SOURCE=.\res\schedules.ico
# End Source File
# Begin Source File

SOURCE=.\res\toolbar_about.ico
# End Source File
# Begin Source File

SOURCE=.\res\toolbar_delete.ico
# End Source File
# Begin Source File

SOURCE=.\res\toolbar_edit.ico
# End Source File
# Begin Source File

SOURCE=.\res\toolbar_help.ico
# End Source File
# Begin Source File

SOURCE=.\res\toolbar_new.ico
# End Source File
# Begin Source File

SOURCE=.\res\toolbar_run.ico
# End Source File
# Begin Source File

SOURCE=.\res\toolbar_settings.ico
# End Source File
# Begin Source File

SOURCE=.\res\tray_off.ico
# End Source File
# Begin Source File

SOURCE=.\res\tray_on.ico
# End Source File
# Begin Source File

SOURCE=.\res\warning.ico
# End Source File
# Begin Source File

SOURCE=.\res\warning_big.ico
# End Source File
# End Group
# Begin Group "Core Classes"

# PROP Default_Filter ""
# Begin Group "Actions"

# PROP Default_Filter ""
# Begin Group "Actions Dialogs"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\CEAction7ZipDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEAction7ZipDlg.h
# End Source File
# Begin Source File

SOURCE=.\CEActionCopyDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionCopyDlg.h
# End Source File
# Begin Source File

SOURCE=.\CEActionDeleteDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionDeleteDlg.h
# End Source File
# Begin Source File

SOURCE=.\CEActionDialog.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionDialog.h
# End Source File
# Begin Source File

SOURCE=.\CEActionExecuteDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionExecuteDlg.h
# End Source File
# Begin Source File

SOURCE=.\CEActionPauseDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionPauseDlg.h
# End Source File
# Begin Source File

SOURCE=.\CEActionPlaySoundDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionPlaySoundDlg.h
# End Source File
# Begin Source File

SOURCE=.\CEActionPowerDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionPowerDlg.h
# End Source File
# Begin Source File

SOURCE=.\CEActionSendMessageDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionSendMessageDlg.h
# End Source File
# Begin Source File

SOURCE=.\CEActionShowMessageDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionShowMessageDlg.h
# End Source File
# End Group
# Begin Source File

SOURCE=.\CEAction.cpp
# End Source File
# Begin Source File

SOURCE=.\CEAction.h
# End Source File
# Begin Source File

SOURCE=.\CEAction7Zip.cpp
# End Source File
# Begin Source File

SOURCE=.\CEAction7Zip.h
# End Source File
# Begin Source File

SOURCE=.\CEActionCopy.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionCopy.h
# End Source File
# Begin Source File

SOURCE=.\CEActionDelete.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionDelete.h
# End Source File
# Begin Source File

SOURCE=.\CEActionExecute.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionExecute.h
# End Source File
# Begin Source File

SOURCE=.\CEActionPause.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionPause.h
# End Source File
# Begin Source File

SOURCE=.\CEActionPlaySound.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionPlaySound.h
# End Source File
# Begin Source File

SOURCE=.\CEActionPower.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionPower.h
# End Source File
# Begin Source File

SOURCE=.\CEActionsContainer.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionsContainer.h
# End Source File
# Begin Source File

SOURCE=.\CEActionSendMessage.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionSendMessage.h
# End Source File
# Begin Source File

SOURCE=.\CEActionShowMessage.cpp
# End Source File
# Begin Source File

SOURCE=.\CEActionShowMessage.h
# End Source File
# Begin Source File

SOURCE=.\CEAdvancedFilter.cpp
# End Source File
# Begin Source File

SOURCE=.\CEAdvancedFilter.h
# End Source File
# End Group
# Begin Group "Schedules"

# PROP Default_Filter ""
# Begin Group "Schedules Dialogs"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\CEScheduleDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEScheduleDlg.h
# End Source File
# End Group
# Begin Source File

SOURCE=.\CESchedule.cpp
# End Source File
# Begin Source File

SOURCE=.\CESchedule.h
# End Source File
# Begin Source File

SOURCE=.\CESchedulesContainer.cpp
# End Source File
# Begin Source File

SOURCE=.\CESchedulesContainer.h
# End Source File
# End Group
# Begin Group "Events"

# PROP Default_Filter ""
# Begin Group "Events Dialogs"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\CEEventTimeDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEEventTimeDlg.h
# End Source File
# End Group
# Begin Source File

SOURCE=.\CEEvent.cpp
# End Source File
# Begin Source File

SOURCE=.\CEEvent.h
# End Source File
# Begin Source File

SOURCE=.\CEEventsContainer.cpp
# End Source File
# Begin Source File

SOURCE=.\CEEventsContainer.h
# End Source File
# Begin Source File

SOURCE=.\CEEventSystem.cpp
# End Source File
# Begin Source File

SOURCE=.\CEEventSystem.h
# End Source File
# Begin Source File

SOURCE=.\CEEventTime.cpp
# End Source File
# Begin Source File

SOURCE=.\CEEventTime.h
# End Source File
# End Group
# Begin Group "Messages"

# PROP Default_Filter ""
# Begin Group "Messages Dialogs"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\CEMessageDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEMessageDlg.h
# End Source File
# End Group
# Begin Source File

SOURCE=.\CEMessage.cpp
# End Source File
# Begin Source File

SOURCE=.\CEMessage.h
# End Source File
# Begin Source File

SOURCE=.\CEMessagesContainer.cpp
# End Source File
# Begin Source File

SOURCE=.\CEMessagesContainer.h
# End Source File
# End Group
# Begin Group "Folders"

# PROP Default_Filter ""
# Begin Group "Folders Dialogs"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\CEFolderCustomDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEFolderCustomDlg.h
# End Source File
# Begin Source File

SOURCE=.\CEFolderDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEFolderDlg.h
# End Source File
# Begin Source File

SOURCE=.\CEFolderDynamicDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEFolderDynamicDlg.h
# End Source File
# Begin Source File

SOURCE=.\CEFtpFolderDynamicDlg.cpp
# PROP Exclude_From_Build 1
# End Source File
# Begin Source File

SOURCE=.\CEFtpFolderDynamicDlg.h
# PROP Exclude_From_Build 1
# End Source File
# End Group
# Begin Source File

SOURCE=.\CEFolder.cpp
# End Source File
# Begin Source File

SOURCE=.\CEFolder.h
# End Source File
# Begin Source File

SOURCE=.\CEFolderCustom.cpp
# End Source File
# Begin Source File

SOURCE=.\CEFolderCustom.h
# End Source File
# Begin Source File

SOURCE=.\CEFolderDynamic.cpp
# End Source File
# Begin Source File

SOURCE=.\CEFolderDynamic.h
# End Source File
# Begin Source File

SOURCE=.\CEFoldersContainer.cpp
# End Source File
# Begin Source File

SOURCE=.\CEFoldersContainer.h
# End Source File
# Begin Source File

SOURCE=.\CEFtpFolder.cpp
# PROP Exclude_From_Build 1
# End Source File
# Begin Source File

SOURCE=.\CEFtpFolder.h
# PROP Exclude_From_Build 1
# End Source File
# Begin Source File

SOURCE=.\CEFtpFolderDynamic.cpp
# PROP Exclude_From_Build 1
# End Source File
# Begin Source File

SOURCE=.\CEFtpFolderDynamic.h
# PROP Exclude_From_Build 1
# End Source File
# End Group
# Begin Group "Filters"

# PROP Default_Filter ""
# Begin Group "Filters Dialogs"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\CEFilterDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEFilterDlg.h
# End Source File
# End Group
# Begin Source File

SOURCE=.\CEFilter.cpp
# End Source File
# Begin Source File

SOURCE=.\CEFilter.h
# End Source File
# Begin Source File

SOURCE=.\CEFiltersContainer.cpp
# End Source File
# Begin Source File

SOURCE=.\CEFiltersContainer.h
# End Source File
# End Group
# Begin Group "Work classes"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\CEWork.cpp
# End Source File
# Begin Source File

SOURCE=.\CEWork.h
# End Source File
# Begin Source File

SOURCE=.\CEWorksContainer.cpp
# End Source File
# Begin Source File

SOURCE=.\CEWorksContainer.h
# End Source File
# End Group
# Begin Group "Items"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\CEItem.cpp
# End Source File
# Begin Source File

SOURCE=.\CEItem.h
# End Source File
# Begin Source File

SOURCE=.\CEItemFile.cpp
# End Source File
# Begin Source File

SOURCE=.\CEItemFile.h
# End Source File
# Begin Source File

SOURCE=.\CEItemFolder.cpp
# End Source File
# Begin Source File

SOURCE=.\CEItemFolder.h
# End Source File
# Begin Source File

SOURCE=.\CEItemRoot.cpp
# End Source File
# Begin Source File

SOURCE=.\CEItemRoot.h
# End Source File
# Begin Source File

SOURCE=.\CEItemsContainer.cpp
# End Source File
# Begin Source File

SOURCE=.\CEItemsContainer.h
# End Source File
# End Group
# Begin Group "Entrys"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\CEEntryDisk.cpp
# End Source File
# Begin Source File

SOURCE=.\CEEntryDisk.h
# End Source File
# Begin Source File

SOURCE=.\CEEntryFile.cpp
# End Source File
# Begin Source File

SOURCE=.\CEEntryFile.h
# End Source File
# Begin Source File

SOURCE=.\CEEntryFileSystemObject.cpp
# End Source File
# Begin Source File

SOURCE=.\CEEntryFileSystemObject.h
# End Source File
# Begin Source File

SOURCE=.\CEEntryFolder.cpp
# End Source File
# Begin Source File

SOURCE=.\CEEntryFolder.h
# End Source File
# End Group
# Begin Source File

SOURCE=.\CEAbstractContainer.cpp
# End Source File
# Begin Source File

SOURCE=.\CEAbstractContainer.h
# End Source File
# Begin Source File

SOURCE=.\CEAddEntrysDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEAddEntrysDlg.h
# End Source File
# Begin Source File

SOURCE=.\CECore.cpp
# End Source File
# Begin Source File

SOURCE=.\CECore.h
# End Source File
# Begin Source File

SOURCE=.\CEEntry.cpp
# End Source File
# Begin Source File

SOURCE=.\CEEntry.h
# End Source File
# Begin Source File

SOURCE=.\CENewScheduleDlg.cpp
# PROP Exclude_From_Build 1
# End Source File
# Begin Source File

SOURCE=.\CENewScheduleDlg.h
# PROP Exclude_From_Build 1
# End Source File
# End Group
# Begin Group "Controls Classes"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\CButtonST.cpp
# End Source File
# Begin Source File

SOURCE=.\CButtonST.h
# End Source File
# Begin Source File

SOURCE=.\CEAdvButton.cpp
# End Source File
# Begin Source File

SOURCE=.\CEAdvButton.h
# End Source File
# Begin Source File

SOURCE=.\CEBmpButton.cpp
# PROP Exclude_From_Build 1
# End Source File
# Begin Source File

SOURCE=.\CEBmpButton.h
# PROP Exclude_From_Build 1
# End Source File
# Begin Source File

SOURCE=.\CECheckStatic.cpp
# End Source File
# Begin Source File

SOURCE=.\CECheckStatic.h
# End Source File
# Begin Source File

SOURCE=.\CEListCtrl.cpp
# End Source File
# Begin Source File

SOURCE=.\CEListCtrl.h
# End Source File
# Begin Source File

SOURCE=.\CHyperLink.cpp
# End Source File
# Begin Source File

SOURCE=.\CHyperLink.h
# End Source File
# End Group
# Begin Group "System Classes"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\CECriticalSection.h
# End Source File
# Begin Source File

SOURCE=.\CEError.cpp
# End Source File
# Begin Source File

SOURCE=.\CEError.h
# End Source File
# Begin Source File

SOURCE=.\CEFile.cpp
# End Source File
# Begin Source File

SOURCE=.\CEFile.h
# End Source File
# Begin Source File

SOURCE=.\CEFileError.cpp
# End Source File
# Begin Source File

SOURCE=.\CEFileError.h
# End Source File
# Begin Source File

SOURCE=.\CEFilesCopier.cpp
# PROP Exclude_From_Build 1
# End Source File
# Begin Source File

SOURCE=.\CEFilesCopier.h
# PROP Exclude_From_Build 1
# End Source File
# Begin Source File

SOURCE=.\CEGetFromDll.cpp
# End Source File
# Begin Source File

SOURCE=.\CEGetFromDll.h
# End Source File
# Begin Source File

SOURCE=.\CEHelper.cpp
# End Source File
# Begin Source File

SOURCE=.\CEHelper.h
# End Source File
# Begin Source File

SOURCE=.\CEMailSlot.cpp
# End Source File
# Begin Source File

SOURCE=.\CEMailSlot.h
# End Source File
# Begin Source File

SOURCE=.\CEMailSlotMessage.cpp
# End Source File
# Begin Source File

SOURCE=.\CEMailSlotMessage.h
# End Source File
# Begin Source File

SOURCE=.\CEMemoryBuffer.cpp
# End Source File
# Begin Source File

SOURCE=.\CEMemoryBuffer.h
# End Source File
# Begin Source File

SOURCE=.\CEMMtimer.cpp
# End Source File
# Begin Source File

SOURCE=.\CEMMtimer.h
# End Source File
# Begin Source File

SOURCE=.\CEOArray.h
# End Source File
# Begin Source File

SOURCE=.\CEPtrArray.h
# End Source File
# Begin Source File

SOURCE=.\CEPtrAutoArray.h
# End Source File
# End Group
# Begin Group "Interface Casses"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\CEImages.cpp
# End Source File
# Begin Source File

SOURCE=.\CEImages.h
# End Source File
# Begin Source File

SOURCE=.\CELanguage.cpp
# End Source File
# Begin Source File

SOURCE=.\CELanguage.h
# End Source File
# Begin Source File

SOURCE=.\CELanguagesContainer.cpp
# End Source File
# Begin Source File

SOURCE=.\CELanguagesContainer.h
# End Source File
# End Group
# Begin Group "Dialogs Files"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\AboutDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\AboutDlg.h
# End Source File
# Begin Source File

SOURCE=.\CEDialog.cpp
# End Source File
# Begin Source File

SOURCE=.\CEDialog.h
# End Source File
# Begin Source File

SOURCE=.\CEResizeDialog.cpp
# End Source File
# Begin Source File

SOURCE=.\CEResizeDialog.h
# End Source File
# Begin Source File

SOURCE=.\CEUpdaterDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CEUpdaterDlg.h
# End Source File
# End Group
# Begin Group "Settings Classess"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\CESettings.cpp
# End Source File
# Begin Source File

SOURCE=.\CESettings.h
# End Source File
# Begin Source File

SOURCE=.\CESettingsDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\CESettingsDlg.h
# End Source File
# Begin Source File

SOURCE=.\CESettingsInterface.cpp
# End Source File
# Begin Source File

SOURCE=.\CESettingsInterface.h
# End Source File
# Begin Source File

SOURCE=.\CESettingsRunTime.cpp
# End Source File
# Begin Source File

SOURCE=.\CESettingsRunTime.h
# End Source File
# Begin Source File

SOURCE=.\CESettingsSystem.cpp
# End Source File
# Begin Source File

SOURCE=.\CESettingsSystem.h
# End Source File
# Begin Source File

SOURCE=.\CESettingsWindows.cpp
# End Source File
# Begin Source File

SOURCE=.\CESettingsWindows.h
# End Source File
# End Group
# Begin Group "Registry Classes"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\CERegistryFolder.cpp

!IF  "$(CFG)" == "BackUp - Win32 Release"

!ELSEIF  "$(CFG)" == "BackUp - Win32 Debug"

# PROP Exclude_From_Build 1

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\CERegistryFolder.h

!IF  "$(CFG)" == "BackUp - Win32 Release"

!ELSEIF  "$(CFG)" == "BackUp - Win32 Debug"

# PROP Exclude_From_Build 1

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\CERegistryItem.cpp

!IF  "$(CFG)" == "BackUp - Win32 Release"

!ELSEIF  "$(CFG)" == "BackUp - Win32 Debug"

# PROP Exclude_From_Build 1

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\CERegistryItem.h

!IF  "$(CFG)" == "BackUp - Win32 Release"

!ELSEIF  "$(CFG)" == "BackUp - Win32 Debug"

# PROP Exclude_From_Build 1

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\CERegistryValue.cpp

!IF  "$(CFG)" == "BackUp - Win32 Release"

!ELSEIF  "$(CFG)" == "BackUp - Win32 Debug"

# PROP Exclude_From_Build 1

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\CERegistryValue.h

!IF  "$(CFG)" == "BackUp - Win32 Release"

!ELSEIF  "$(CFG)" == "BackUp - Win32 Debug"

# PROP Exclude_From_Build 1

!ENDIF 

# End Source File
# End Group
# Begin Group "Services Classes"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\CEHTTPReader.cpp
# End Source File
# Begin Source File

SOURCE=.\CEHTTPReader.h
# End Source File
# Begin Source File

SOURCE=.\CERichEditCtrl.cpp
# End Source File
# Begin Source File

SOURCE=.\CERichEditCtrl.h
# End Source File
# Begin Source File

SOURCE=.\CERichEditMemoryStorage.cpp
# End Source File
# Begin Source File

SOURCE=.\CERichEditMemoryStorage.h
# End Source File
# Begin Source File

SOURCE=.\CEUpdaterService.cpp
# End Source File
# Begin Source File

SOURCE=.\CEUpdaterService.h
# End Source File
# End Group
# Begin Group "7zip"

# PROP Default_Filter ""
# Begin Group "Windows"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\7zip\Windows\DLL.cpp
# End Source File
# Begin Source File

SOURCE=.\7zip\Windows\DLL.h
# End Source File
# Begin Source File

SOURCE=.\7zip\Windows\FileDir.cpp
# End Source File
# Begin Source File

SOURCE=.\7zip\Windows\FileDir.h
# End Source File
# Begin Source File

SOURCE=.\7zip\Windows\FileFind.cpp
# End Source File
# Begin Source File

SOURCE=.\7zip\Windows\FileFind.h
# End Source File
# Begin Source File

SOURCE=.\7zip\Windows\FileIO.cpp
# End Source File
# Begin Source File

SOURCE=.\7zip\Windows\FileIO.h
# End Source File
# Begin Source File

SOURCE=.\7zip\Windows\FileName.cpp
# End Source File
# Begin Source File

SOURCE=.\7zip\Windows\FileName.h
# End Source File
# Begin Source File

SOURCE=.\7zip\Windows\PropVariant.cpp
# End Source File
# Begin Source File

SOURCE=.\7zip\Windows\PropVariant.h
# End Source File
# Begin Source File

SOURCE=.\7zip\Windows\PropVariantConversions.cpp
# End Source File
# Begin Source File

SOURCE=.\7zip\Windows\PropVariantConversions.h
# End Source File
# End Group
# Begin Group "Common"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\7zip\Common\IntToString.cpp
# End Source File
# Begin Source File

SOURCE=.\7zip\Common\IntToString.h
# End Source File
# Begin Source File

SOURCE=.\7zip\Common\MyString.cpp
# End Source File
# Begin Source File

SOURCE=.\7zip\Common\MyString.h
# End Source File
# Begin Source File

SOURCE=.\7zip\Common\MyVector.cpp
# End Source File
# Begin Source File

SOURCE=.\7zip\Common\MyVector.h
# End Source File
# Begin Source File

SOURCE=.\7zip\Common\StringConvert.cpp
# End Source File
# Begin Source File

SOURCE=.\7zip\Common\StringConvert.h
# End Source File
# Begin Source File

SOURCE=.\7zip\Common\Wildcard.cpp
# End Source File
# Begin Source File

SOURCE=.\7zip\Common\Wildcard.h
# End Source File
# End Group
# Begin Group "7zip Common"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\7zip\7zip\Common\FileStreams.cpp
# End Source File
# Begin Source File

SOURCE=.\7zip\7zip\Common\FileStreams.h
# End Source File
# End Group
# Begin Source File

SOURCE=.\7zip\CE7Zip.cpp
# End Source File
# Begin Source File

SOURCE=.\7zip\CE7Zip.h
# End Source File
# End Group
# End Target
# End Project
