#include "Command.h"

#include "Editor.h" // IWYU pragma: keep 

void SelectCommand::execute()
{
    if (editor->selectedIDs.contains(targetID)) {
        return;
    }

    editor->selectedIDs.clear();
    editor->selectedIDs.insert(targetID);
    editor->notify();
}

void DeselectCommand::execute()
{
    editor->selectedIDs.clear();
    editor->notify();
}
