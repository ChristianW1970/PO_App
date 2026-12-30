#pragma once

#include "ListDialog.h"

// The concrete lists of the application.
ListSpec developerListSpec(DeveloperStatus status);
ListSpec epicListSpec();
ListSpec storyListSpec();
ListSpec sprintListSpec();
ListSpec releaseListSpec();
ListSpec skillListSpec();
ListSpec storyStatusListSpec();
