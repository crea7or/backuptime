#pragma once

#include "../engine/interfaces.h"

class CoreObject;

namespace backup {
namespace ui {
void ConfigureNativeReports(bool include_files);
void QueueNativeReport(const engine::Report& report);
void DrainNativeReports(CoreObject* core);
}  // namespace ui
}  // namespace backup
