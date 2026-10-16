#pragma once

#include <Windows.h>
#include <objbase.h>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "../picojson_utils.h"

// The bundled archive SDK uses incomplete COM types and legacy declarations.
#pragma warning(disable : 4097 4150 4711)
