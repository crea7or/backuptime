#pragma once

#include "../AutoBuildCount.h"

#define BACKUP_DEPLOYMENT_ABI 1
#define BACKUP_VERSION_MAJOR 2
#define BACKUP_VERSION_MINOR 0
#if BUILDCOUNT_VERSION != (BACKUP_VERSION_MAJOR * 100 + BACKUP_VERSION_MINOR)
#error update the component resource version to match AutoBuildCount
#endif
