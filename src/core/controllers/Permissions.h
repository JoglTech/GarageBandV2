#pragma once

#include <QObject>

#include <functional>

namespace gb::Permissions {

/// Asks the OS for microphone access (macOS shows its consent dialog once).
/// @p done is invoked exactly once on the GUI thread with the result. On platforms
/// without a permission system access is granted immediately.
void requestMicrophone(QObject *context, std::function<void(bool granted)> done);

} // namespace gb::Permissions
