#include "Controller.h"

#include "Action.h"
#include "Command.h"
#include "Document.h"
#include "Editor.h"
#include "Event.h"
#include "LayoutContext.h"
#include "LayoutInflater.h"
#include "MusicFont.h"
#include "NoteValueInput.h"
#include "PitchSpelling.h"
#include "Responder.h"
#include "State.h"
#include "StructureInput.h"
#include "Type.h"
#include "Util.h"
#include "View.h"
#include "ViewContext.h"
#include "ViewInflater.h"
#include "Window.h"

#include <expected>
#include <filesystem>
#include <format>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

std::shared_ptr<Controller> Controller::create(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font)
{
    auto controller = std::make_shared<Controller>(Controller(document, font));
    controller->window->controller = controller;
    return controller;
}

Controller::Controller(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font)
    : document(document)
{
    editor = std::make_shared<Editor>();
    editor->document = document;
    state = std::make_shared<NormalState>();
    state->editor = editor;

    layoutCtx = std::make_shared<LayoutContext>(document, font);
    viewCtx = std::make_shared<ViewContext>(document, editor, state);

    window = std::make_shared<Window>();
    window->layoutInflater = std::make_unique<LayoutInflater>();
    window->layoutInflater->ctx = layoutCtx;
    window->viewInflater = std::make_unique<ViewInflater>();
    window->viewInflater->ctx = viewCtx;

    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::C), ActionNoteC});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::D), ActionNoteD});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::E), ActionNoteE});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::F), ActionNoteF});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::G), ActionNoteG});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::A), ActionNoteA});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::B), ActionNoteB});

    // `0` is a fret on a tab row. The sharp is `^` on a JIS keyboard and `=` on a US one, which are on the same place.
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Num0), ActionNatural});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Minus), ActionFlat});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::AsciiCircum), ActionSharp});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Equal), ActionSharp});

    for (auto key : {Key::Num1, Key::Num2, Key::Num3, Key::Num4, Key::Num5, Key::Num6, Key::Num7, Key::Num8, Key::Num9, Key::Period, Key::Slash}) {
        keyMap.insert({KeyEquivalent(KeyModifier::None, key), ActionTypeNoteValue});
    }
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Q), ActionStartNoteValue});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Enter), ActionConfirm});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Escape), ActionCancel});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Backspace), ActionBackspace});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Delete), ActionDelete});

    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Space), ActionRest});
    keyMap.insert({KeyEquivalent(KeyModifier::Shift, Key::H), ActionHold});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::T), ActionTie});
    keyMap.insert({KeyEquivalent(KeyModifier::Shift, Key::S), ActionSlur});

    keyMap.insert({KeyEquivalent(KeyModifier::Shift, Key::M), ActionTimeSignatureField});
    keyMap.insert({KeyEquivalent(KeyModifier::Shift, Key::K), ActionKeySignatureField});
    keyMap.insert({KeyEquivalent(KeyModifier::Shift, Key::C), ActionClefField});
    keyMap.insert({KeyEquivalent(KeyModifier::Shift, Key::B), ActionBarlineField});

    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Left), ActionPreviousEvent});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Right), ActionNextEvent});
    keyMap.insert({KeyEquivalent(KeyModifier::Control, Key::Left), ActionPreviousMeasure});
    keyMap.insert({KeyEquivalent(KeyModifier::Control, Key::Right), ActionNextMeasure});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::PageUp), ActionPreviousScreen});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::PageDown), ActionNextScreen});
    keyMap.insert({KeyEquivalent(KeyModifier::Control, Key::Home), ActionStartOfPiece});
    keyMap.insert({KeyEquivalent(KeyModifier::Control, Key::End), ActionEndOfPiece});

    keyMap.insert({KeyEquivalent(KeyModifier::Alt, Key::Up), ActionStaffAbove});
    keyMap.insert({KeyEquivalent(KeyModifier::Alt, Key::Down), ActionStaffBelow});
    keyMap.insert({KeyEquivalent(KeyModifier::Shift, Key::V), ActionNextVoice});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Tab), ActionSwitchRow});

    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Up), ActionPitchUp});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Down), ActionPitchDown});
    keyMap.insert({KeyEquivalent(KeyModifier::Control, Key::Up), ActionPitchOctaveUp});
    keyMap.insert({KeyEquivalent(KeyModifier::Control, Key::Down), ActionPitchOctaveDown});
    keyMap.insert({KeyEquivalent(KeyModifier::Shift, Key::Up), ActionOctaveUp});
    keyMap.insert({KeyEquivalent(KeyModifier::Shift, Key::Down), ActionOctaveDown});

#ifndef NDEBUG
    keyMap.insert({KeyEquivalent(KeyModifier::Control | KeyModifier::Shift, Key::T), ActionCycleNotation});
#endif

    keyMap.insert({KeyEquivalent(KeyModifier::Control, Key::Z), ActionUndo});
    keyMap.insert({KeyEquivalent(KeyModifier::Control | KeyModifier::Shift, Key::Z), ActionRedo});

    keyMap.insert({KeyEquivalent(KeyModifier::Control, Key::N), ActionNewDocument});
    keyMap.insert({KeyEquivalent(KeyModifier::Control, Key::O), ActionOpen});
    keyMap.insert({KeyEquivalent(KeyModifier::Control, Key::S), ActionSave});
    keyMap.insert({KeyEquivalent(KeyModifier::Control | KeyModifier::Shift, Key::S), ActionSaveAs});
    keyMap.insert({KeyEquivalent(KeyModifier::Control, Key::W), ActionClose});
}

void Controller::addObserver(std::shared_ptr<Controller::Observer> observer)
{
    observers.push_back(observer);
}

void Controller::notify()
{
    std::erase_if(observers, [&](auto &&weak) {
        if (auto observer = weak.lock()) {
            observer->update(*this);
            return false;
        }
        return true;
    });
}

void Controller::changeState(std::shared_ptr<State> nextState)
{
    if (!nextState) {
        return;
    }

    state->exit();
    state = nextState;
    state->entry();

    viewCtx->state = state;
}

namespace {

// Entering the same note, rest or typed key again and again while a key is held is never meant.
bool ignoresRepeat(const Action &action)
{
    switch (action) {
    case ActionNoteC:
    case ActionNoteD:
    case ActionNoteE:
    case ActionNoteF:
    case ActionNoteG:
    case ActionNoteA:
    case ActionNoteB:
    case ActionNatural:
    case ActionFlat:
    case ActionSharp:
    case ActionStartNoteValue:
    case ActionTypeNoteValue:
    case ActionRest:
    case ActionHold:
    case ActionTie:
    case ActionSlur:
    case ActionTimeSignatureField:
    case ActionKeySignatureField:
    case ActionClefField:
    case ActionBarlineField:
    case ActionCycleNotation:
    case ActionNewDocument:
    case ActionOpen:
    case ActionSave:
    case ActionSaveAs:
    case ActionClose:
        return true;
    default:
        return false;
    }
}

bool isNoteAction(const Action &action)
{
    return action == ActionNoteC || action == ActionNoteD || action == ActionNoteE || action == ActionNoteF || action == ActionNoteG || action == ActionNoteA || action == ActionNoteB;
}

bool isAccidentalAction(const Action &action)
{
    return action == ActionNatural || action == ActionFlat || action == ActionSharp;
}

// The character that a key types in a field. See StructureInput.h.
std::optional<char> fieldKey(Key key)
{
    switch (key) {
    case Key::Num0:
    case Key::Num1:
    case Key::Num2:
    case Key::Num3:
    case Key::Num4:
    case Key::Num5:
    case Key::Num6:
    case Key::Num7:
    case Key::Num8:
    case Key::Num9:
        return static_cast<char>('0' + (static_cast<int>(key) - static_cast<int>(Key::Num0)));
    case Key::A:
        return 'A';
    case Key::B:
        return 'B';
    case Key::C:
        return 'C';
    case Key::D:
        return 'D';
    case Key::E:
        return 'E';
    case Key::F:
        return 'F';
    case Key::G:
        return 'G';
    case Key::P:
        return 'P';
    case Key::R:
        return 'R';
    case Key::Slash:
        return '/';
    case Key::Minus:
        return '-';
    case Key::AsciiCircum:
    case Key::Equal:
        return '^';
    default:
        return std::nullopt;
    }
}

std::string accidentalName(int alter)
{
    switch (alter) {
    case -2:
        return "double flat";
    case -1:
        return "flat";
    case 0:
        return "natural";
    case 1:
        return "sharp";
    case 2:
        return "double sharp";
    default:
        throw std::logic_error("No accidental has this alter");
    }
}

char noteValueKey(Key key)
{
    switch (key) {
    case Key::Num0:
        return '0';
    case Key::Num1:
        return '1';
    case Key::Num2:
        return '2';
    case Key::Num3:
        return '3';
    case Key::Num4:
        return '4';
    case Key::Num5:
        return '5';
    case Key::Num6:
        return '6';
    case Key::Num7:
        return '7';
    case Key::Num8:
        return '8';
    case Key::Num9:
        return '9';
    case Key::Period:
        return '.';
    case Key::Slash:
        return '/';
    default:
        throw std::logic_error("The key does not type a note value");
    }
}

}

void Controller::releaseAllKeys()
{
    auto keys = std::exchange(pressedKeys, {});
    for (auto key : keys) {
        changeState(state->keyUp(key));
    }
    notify();
}

bool Controller::handleEvent(const Event &event)
{
    if (!event.is<KeyEvent>()) {
        return false;
    }

    auto &keyEvent = event.as<KeyEvent>();
    switch (keyEvent.type) {
    case KeyEventType::Down:
        keyDown(keyEvent);
        return true;
    case KeyEventType::Up:
        keyUp(keyEvent);
        return true;
    }
    throw std::logic_error("Unknown KeyEventType");
}

void Controller::keyDown(const KeyEvent &keyEvent)
{
    if (keyEvent.key != Key::Unknown && !keyEvent.repeat) {
        pressedKeys.insert(keyEvent.key);
    }
    if (auto field = state->cast<FieldState>()) {
        typeInField(*field, keyEvent);
        return;
    }

    auto it = keyMap.find(KeyEquivalent(keyEvent.modifier, keyEvent.key));
    // A note name pressed before Shift is up, such as after Shift + Up in a chord, would be a command.
    // While a chord is open, it enters the note as without Shift.
    if (keyEvent.modifier == KeyModifier::Shift && state->is<ChordState>()) {
        auto plain = keyMap.find(KeyEquivalent(KeyModifier::None, keyEvent.key));
        if (plain != keyMap.end() && isNoteAction(plain->second)) {
            it = plain;
        }
    }
    if (it == keyMap.end()) {
        return;
    }
    if (keyEvent.repeat && ignoresRepeat(it->second)) {
        return;
    }
    util::debugln(util::debug_category::input, "Action {}", it->second);

    editor->notice.reset();
    if (waitingFret && finishWaitingFret(it->second, keyEvent.key)) {
        window->revealCursor();
        notify();
        return;
    }

    if (pendingAlter && !isNoteAction(it->second) && !isAccidentalAction(it->second)) {
        pendingAlter.reset();
        // These take back the accidental, as they do for a note value being typed.
        if (it->second == ActionCancel || it->second == ActionBackspace) {
            notify();
            return;
        }
    }

    std::shared_ptr<State> nextState;
    auto onTabRow = editor->cursorRow() == StaffRow::Tab;

    switch (it->second) {
    case ActionNoteC:
        nextState = state->note(NoteStep::C, std::exchange(pendingAlter, std::nullopt));
        break;
    case ActionNoteD:
        nextState = state->note(NoteStep::D, std::exchange(pendingAlter, std::nullopt));
        break;
    case ActionNoteE:
        nextState = state->note(NoteStep::E, std::exchange(pendingAlter, std::nullopt));
        break;
    case ActionNoteF:
        nextState = state->note(NoteStep::F, std::exchange(pendingAlter, std::nullopt));
        break;
    case ActionNoteG:
        nextState = state->note(NoteStep::G, std::exchange(pendingAlter, std::nullopt));
        break;
    case ActionNoteA:
        nextState = state->note(NoteStep::A, std::exchange(pendingAlter, std::nullopt));
        break;
    case ActionNoteB:
        nextState = state->note(NoteStep::B, std::exchange(pendingAlter, std::nullopt));
        break;
    // The fret gives the pitch on a tab row, so there `0` is a digit, and the other accidentals do nothing.
    case ActionNatural:
        nextState = onTabRow ? typeDigit('0') : typeAccidental(0);
        break;
    case ActionFlat:
        nextState = onTabRow ? nullptr : typeAccidental(-1);
        break;
    case ActionSharp:
        nextState = onTabRow ? nullptr : typeAccidental(1);
        break;
    case ActionStartNoteValue:
        nextState = state->startNoteValue();
        break;
    case ActionTypeNoteValue:
        nextState = typeDigit(noteValueKey(keyEvent.key));
        break;
    case ActionConfirm:
        nextState = state->confirm();
        break;
    case ActionCancel:
        nextState = state->cancel();
        break;
    case ActionBackspace:
        nextState = state->backspace();
        break;
    case ActionDelete:
        nextState = state->deleteForward();
        break;
    case ActionRest:
        nextState = state->rest();
        break;
    case ActionHold:
        nextState = state->toggleHold();
        break;
    case ActionTie:
        nextState = state->tie();
        break;
    case ActionSlur:
        nextState = state->toggleSlur();
        break;
    case ActionTimeSignatureField:
        nextState = state->openField(StructureField::TimeSignature);
        break;
    case ActionKeySignatureField:
        nextState = state->openField(StructureField::KeySignature);
        break;
    case ActionClefField:
        nextState = state->openField(StructureField::Clef);
        break;
    case ActionBarlineField:
        nextState = state->openField(StructureField::Barline);
        break;
    case ActionPreviousEvent:
        nextState = state->moveCursorByEvent(-1);
        break;
    case ActionNextEvent:
        nextState = state->moveCursorByEvent(1);
        break;
    case ActionPreviousMeasure:
        nextState = state->moveCursorByMeasure(-1);
        break;
    case ActionNextMeasure:
        nextState = state->moveCursorByMeasure(1);
        break;
    case ActionPreviousScreen:
        nextState = moveCursorByScreen(-1);
        break;
    case ActionNextScreen:
        nextState = moveCursorByScreen(1);
        break;
    case ActionStartOfPiece:
        nextState = state->moveCursorToMeasure(1);
        break;
    case ActionEndOfPiece:
        nextState = state->moveCursorToMeasure(document->measureCount() + 1);
        break;
    case ActionStaffAbove:
        nextState = state->moveCursorToStaff(-1);
        break;
    case ActionStaffBelow:
        nextState = state->moveCursorToStaff(1);
        break;
    case ActionNextVoice:
        nextState = state->moveCursorToVoice(1);
        break;
    case ActionSwitchRow:
        nextState = state->switchRow();
        break;
    // On a tab row, the arrows choose the string, and the fret gives the pitch.
    case ActionPitchUp:
        nextState = onTabRow ? state->moveCursorToString(-1) : state->movePitch(1, PitchStep::Semitone);
        break;
    case ActionPitchDown:
        nextState = onTabRow ? state->moveCursorToString(1) : state->movePitch(-1, PitchStep::Semitone);
        break;
    case ActionPitchOctaveUp:
        nextState = state->movePitch(1, PitchStep::Octave);
        break;
    case ActionPitchOctaveDown:
        nextState = state->movePitch(-1, PitchStep::Octave);
        break;
    // On a tab row the fret gives the pitch, so there is no octave for the next notes, and Shift moves a note to another string.
    case ActionOctaveUp:
        nextState = onTabRow ? state->moveNoteToString(-1) : state->moveOctave(1);
        break;
    case ActionOctaveDown:
        nextState = onTabRow ? state->moveNoteToString(1) : state->moveOctave(-1);
        break;
    case ActionCycleNotation:
        nextState = state->cycleNotation();
        break;
    case ActionUndo:
        nextState = state->undo();
        break;
    case ActionRedo:
        nextState = state->redo();
        break;
    case ActionNewDocument:
    case ActionOpen:
    case ActionSave:
    case ActionSaveAs:
    case ActionClose:
        Action::send(*this, it->second);
        break;
    }

    changeState(nextState);
    window->revealCursor();
    notify();
}

void Controller::keyUp(const KeyEvent &keyEvent)
{
    // X11 reports key repeat as pairs of release and press, both marked as repeat.
    if (keyEvent.repeat) {
        return;
    }
    // A key that went down before the focus came here has no key-up to handle.
    if (pressedKeys.erase(keyEvent.key) == 0) {
        return;
    }
    changeState(state->keyUp(keyEvent.key));
    window->revealCursor();
    notify();
}

// The cursor goes to the measure that would be at its place on the screen one screen further, and the window scrolls with it.
// So the cursor keeps its place on the screen, as far as the pages allow.
std::shared_ptr<State> Controller::moveCursorByScreen(int direction)
{
    auto before = window->cursorRect();
    if (!before) {
        return nullptr;
    }
    auto target = before->center() - Point(0, static_cast<float>(direction) * window->viewportHeight());
    auto measureNumber = window->measureNear(target);
    if (!measureNumber) {
        return nullptr;
    }

    auto nextState = state->moveCursorToMeasure(*measureNumber);
    if (auto after = window->cursorRect()) {
        window->scrollTo(window->scrollTop() + before->center().y - after->center().y);
    }
    return nextState;
}

// The keys of a field are its text, and are not looked up in the key map.
// Keys with Ctrl or Alt type nothing, and Shift does not matter, so that it can still be down from the key that opened the field.
void Controller::typeInField(FieldState &field, const KeyEvent &keyEvent)
{
    editor->notice.reset();
    std::shared_ptr<State> nextState;
    switch (keyEvent.key) {
    case Key::Enter:
        nextState = field.confirm();
        break;
    case Key::Escape:
        nextState = field.cancel();
        break;
    case Key::Backspace:
        nextState = field.backspace();
        break;
    default:
        auto modifiers = keyEvent.modifier & KeyModifier::Control || keyEvent.modifier & KeyModifier::Alt;
        if (auto key = fieldKey(keyEvent.key); key && !modifiers && !keyEvent.repeat) {
            nextState = field.typeKey(*key);
        }
        break;
    }
    changeState(nextState);
    window->revealCursor();
    notify();
}

// On a tab row, the digits type frets, and a note value only after Q. See docs/decisions/0050-fret-keys.md.
std::shared_ptr<State> Controller::typeDigit(char key)
{
    if (editor->cursorRow() == StaffRow::Tab && !state->is<NoteValueState>()) {
        return typeFret(key);
    }
    return state->typeNoteValue(key);
}

std::shared_ptr<State> Controller::typeAccidental(int alter)
{
    // An accidental confirms a note value being typed, as a note name does, and is ignored when that fails.
    if (state->is<NoteValueState>()) {
        auto normal = state->confirm();
        if (!normal) {
            return nullptr;
        }
        changeState(normal);
    }
    // The same key again doubles a flat or a sharp, and a third time keeps the double one.
    if (alter != 0 && (pendingAlter == alter || pendingAlter == alter * 2)) {
        pendingAlter = alter * 2;
    }
    else {
        pendingAlter = alter;
    }
    return nullptr;
}

// `.` and `/` belong to note values, and do nothing on a tab row.
std::shared_ptr<State> Controller::typeFret(char key)
{
    if (key < '0' || '9' < key) {
        return nullptr;
    }
    auto digit = key - '0';
    // 1 and 2 can begin the frets 10 to 24.
    if (digit == 1 || digit == 2) {
        waitingFret = digit;
        return nullptr;
    }
    return state->fret(digit);
}

bool Controller::finishWaitingFret(const Action &action, Key key)
{
    auto first = *std::exchange(waitingFret, std::nullopt);
    auto typed = action == ActionTypeNoteValue || action == ActionNatural ? noteValueKey(key) : '\0';
    if ('0' <= typed && typed <= '9') {
        auto fret = first * 10 + (typed - '0');
        if (MaxFret < fret) {
            editor->notice = std::format("{} is past the highest fret, {}", fret, MaxFret);
        }
        else {
            changeState(state->fret(fret));
        }
        return true;
    }

    // These take back the digit, as they do for a note value being typed.
    if (action == ActionCancel || action == ActionBackspace) {
        return true;
    }
    changeState(state->fret(first));
    return false;
}

std::function<void(Responder &, const Action &)> Controller::respondsTo(const Action &action)
{
    if (action == ActionClick) {
        return Action::respondWith(this, &Controller::actionClick);
    }

    return Responder::respondsTo(action);
}

std::shared_ptr<Responder> Controller::nextResponder()
{
    return appResponder.lock();
}

void Controller::actionClick(Responder &from, const Action &action)
{
    std::shared_ptr<State> nextState;

    // Elements that the layout makes up, such as the barline at the end of a measure with none in the document, have no ID.
    auto id = from.is<ElementView>() ? from.as<ElementView>().modelID() : ID::zero();
    if (id) {
        nextState = state->select(id);
    }
    else {
        nextState = state->deselect();
    }

    changeState(nextState);
    notify();
}

std::expected<void, std::string> Controller::save(const std::filesystem::path &filepath)
{
    changeState(state->finishChord());
    auto result = document->save(filepath);
    if (result) {
        editor->markSaved();
    }
    notify();
    return result;
}

std::string Controller::statusText()
{
    auto text = std::format("Note value: {}", noteValueName(editor->selectedNoteValue, editor->selectedTuplet));
    if (auto typing = state->cast<NoteValueState>()) {
        text += "    Typing:";
        if (!typing->keys.empty()) {
            text += " " + typing->keys;
        }
        if (typing->error) {
            text += std::format(" ({})", *typing->error);
        }
    }
    if (pendingAlter) {
        text += "    Accidental: " + accidentalName(*pendingAlter);
    }
    if (auto field = state->cast<FieldState>()) {
        text += std::format("    {}:", fieldName(field->field));
        if (!field->keys.empty()) {
            text += " " + field->keys;
        }
        if (field->error) {
            text += std::format(" ({})", *field->error);
        }
    }
    text += std::format("    Octave: {}    Voice: {}", editor->octave(), editor->cursor.voice + 1);
    // The digits type frets on a tab row and note values on a standard row, so a staff with a tab row tells which one the cursor is on.
    if (rowsOf(*editor->cursorStaff()).back() == StaffRow::Tab) {
        if (editor->cursorRow() == StaffRow::Tab) {
            text += std::format("    Row: tab    String: {}", editor->cursorString());
            if (waitingFret) {
                text += std::format("    Fret: {}", *waitingFret);
            }
        }
        else {
            text += "    Row: standard";
        }
    }
    if (editor->hold) {
        text += "    Hold";
    }
    if (editor->slur) {
        text += "    Slur";
    }
    if (editor->notice) {
        text += "    " + *editor->notice;
    }
    return text;
}
