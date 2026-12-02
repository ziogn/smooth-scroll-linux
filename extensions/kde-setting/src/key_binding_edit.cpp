// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Wayne6530

#include "key_binding_edit.h"

#include <QAbstractTextDocumentLayout>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextOption>
#include <QtMath>

#include <KLocalizedString>

namespace SmoothScrollSettings
{
namespace
{

struct KeyboardKeyLabel
{
  int code;
  const char* label;
};

// The key code reference in config/smooth-scroll.toml lists the common keys;
// this table also names letters, digits, punctuation, the keypad and the media
// keys. The label doubles as the translation msgid so the name and its code are
// always translated as one unit, exactly like pointerButtonLabels().
const KeyboardKeyLabel keyboardKeyLabels[] = {
    {1, "Esc (1)"},
    {2, "1 (2)"},
    {3, "2 (3)"},
    {4, "3 (4)"},
    {5, "4 (5)"},
    {6, "5 (6)"},
    {7, "6 (7)"},
    {8, "7 (8)"},
    {9, "8 (9)"},
    {10, "9 (10)"},
    {11, "0 (11)"},
    {12, "Minus (12)"},
    {13, "Equal (13)"},
    {14, "Backspace (14)"},
    {15, "Tab (15)"},
    {16, "Q (16)"},
    {17, "W (17)"},
    {18, "E (18)"},
    {19, "R (19)"},
    {20, "T (20)"},
    {21, "Y (21)"},
    {22, "U (22)"},
    {23, "I (23)"},
    {24, "O (24)"},
    {25, "P (25)"},
    {26, "Left Bracket (26)"},
    {27, "Right Bracket (27)"},
    {28, "Enter (28)"},
    {29, "Left Ctrl (29)"},
    {30, "A (30)"},
    {31, "S (31)"},
    {32, "D (32)"},
    {33, "F (33)"},
    {34, "G (34)"},
    {35, "H (35)"},
    {36, "J (36)"},
    {37, "K (37)"},
    {38, "L (38)"},
    {39, "Semicolon (39)"},
    {40, "Apostrophe (40)"},
    {41, "Grave (41)"},
    {42, "Left Shift (42)"},
    {43, "Backslash (43)"},
    {44, "Z (44)"},
    {45, "X (45)"},
    {46, "C (46)"},
    {47, "V (47)"},
    {48, "B (48)"},
    {49, "N (49)"},
    {50, "M (50)"},
    {51, "Comma (51)"},
    {52, "Period (52)"},
    {53, "Slash (53)"},
    {54, "Right Shift (54)"},
    {55, "Keypad * (55)"},
    {56, "Left Alt (56)"},
    {57, "Space (57)"},
    {58, "Caps Lock (58)"},
    {59, "F1 (59)"},
    {60, "F2 (60)"},
    {61, "F3 (61)"},
    {62, "F4 (62)"},
    {63, "F5 (63)"},
    {64, "F6 (64)"},
    {65, "F7 (65)"},
    {66, "F8 (66)"},
    {67, "F9 (67)"},
    {68, "F10 (68)"},
    {69, "Num Lock (69)"},
    {70, "Scroll Lock (70)"},
    {71, "Keypad 7 (71)"},
    {72, "Keypad 8 (72)"},
    {73, "Keypad 9 (73)"},
    {74, "Keypad - (74)"},
    {75, "Keypad 4 (75)"},
    {76, "Keypad 5 (76)"},
    {77, "Keypad 6 (77)"},
    {78, "Keypad + (78)"},
    {79, "Keypad 1 (79)"},
    {80, "Keypad 2 (80)"},
    {81, "Keypad 3 (81)"},
    {82, "Keypad 0 (82)"},
    {83, "Keypad . (83)"},
    {86, "102nd (86)"},
    {87, "F11 (87)"},
    {88, "F12 (88)"},
    {96, "Keypad Enter (96)"},
    {97, "Right Ctrl (97)"},
    {98, "Keypad / (98)"},
    {99, "Print Screen (99)"},
    {100, "Right Alt (100)"},
    {102, "Home (102)"},
    {103, "Up (103)"},
    {104, "Page Up (104)"},
    {105, "Left Arrow (105)"},
    {106, "Right Arrow (106)"},
    {107, "End (107)"},
    {108, "Down (108)"},
    {109, "Page Down (109)"},
    {110, "Insert (110)"},
    {111, "Delete (111)"},
    {113, "Mute (113)"},
    {114, "Volume Down (114)"},
    {115, "Volume Up (115)"},
    {116, "Power (116)"},
    {117, "Keypad = (117)"},
    {118, "Keypad +/- (118)"},
    {119, "Pause (119)"},
    {121, "Keypad , (121)"},
    {125, "Left Meta (125)"},
    {126, "Right Meta (126)"},
    {127, "Compose (127)"},
    {128, "Stop (128)"},
    {139, "Menu (139)"},
    {140, "Calculator (140)"},
    {142, "Sleep (142)"},
    {143, "Wake Up (143)"},
    {150, "WWW (150)"},
    {152, "Screen Lock (152)"},
    {155, "Mail (155)"},
    {158, "Back (158)"},
    {159, "Forward (159)"},
    {163, "Next Song (163)"},
    {164, "Play/Pause (164)"},
    {165, "Previous Song (165)"},
    {166, "Stop CD (166)"},
    {167, "Record (167)"},
    {168, "Rewind (168)"},
    {171, "Config (171)"},
    {172, "Home Page (172)"},
    {173, "Refresh (173)"},
    {174, "Exit (174)"},
    {179, "Keypad ( (179)"},
    {180, "Keypad ) (180)"},
    {183, "F13 (183)"},
    {184, "F14 (184)"},
    {185, "F15 (185)"},
    {186, "F16 (186)"},
    {187, "F17 (187)"},
    {188, "F18 (188)"},
    {189, "F19 (189)"},
    {190, "F20 (190)"},
    {191, "F21 (191)"},
    {192, "F22 (192)"},
    {193, "F23 (193)"},
    {194, "F24 (194)"},
    {200, "Play CD (200)"},
    {201, "Pause CD (201)"},
    {205, "Suspend (205)"},
    {207, "Play (207)"},
    {208, "Fast Forward (208)"},
    {212, "Camera (212)"},
    {217, "Search (217)"},
    {224, "Brightness Down (224)"},
    {225, "Brightness Up (225)"},
    {226, "Media (226)"},
    {228, "Keyboard Backlight Toggle (228)"},
    {229, "Keyboard Backlight Down (229)"},
    {230, "Keyboard Backlight Up (230)"},
    {237, "Bluetooth (237)"},
    {238, "WLAN (238)"},
    {243, "RF Kill (243)"},
    {248, "Mic Mute (248)"},
};

}  // namespace

QString keyboardKeyLabel(int code)
{
  for (const KeyboardKeyLabel& entry : keyboardKeyLabels)
  {
    if (entry.code == code)
      return i18nd("smooth-scroll-settings", entry.label);
  }
  return QString::number(code);
}

QString displayKeyArray(const QVariantList& values)
{
  QStringList parts;
  for (const QVariant& value : values)
    parts.push_back(keyboardKeyLabel(value.toInt()));
  return parts.join(QStringLiteral(", "));
}

// Accepts both the plain integer form ("42, 54") and the labelled form
// ("Left Shift (42), Right Shift (54)"), including a mix of the two. Key names
// are not validated: the label of a code may differ between translations, so
// only the bracketed code is significant.
bool parseKeyArray(const QString& text, QVariantList* values)
{
  values->clear();
  const QString trimmed = text.trimmed();
  if (trimmed.isEmpty())
    return true;

  const QStringList segments = trimmed.split(QRegularExpression(QStringLiteral("[,，]")),
                                             Qt::SkipEmptyParts);
  const QRegularExpression labelled(QStringLiteral("^(.+?)[(（]\\s*(-?[0-9]+)\\s*[)）]$"));
  for (const QString& segment : segments)
  {
    const QString part = segment.trimmed();
    if (part.isEmpty())
      continue;
    const QRegularExpressionMatch match = labelled.match(part);
    if (match.hasMatch())
    {
      bool ok = false;
      const int code = match.captured(2).toInt(&ok);
      if (!ok)
        return false;
      values->push_back(code);
      continue;
    }
    const QStringList numbers = part.split(QRegularExpression(QStringLiteral("\\s+")),
                                            Qt::SkipEmptyParts);
    for (const QString& numberText : numbers)
    {
      bool ok = false;
      const int code = numberText.toInt(&ok);
      if (!ok)
        return false;
      values->push_back(code);
    }
  }
  return true;
}

bool keyboardKeyCountAllowed(int current, int next)
{
  return next <= qMax(MaxKeyboardKeys, current);
}

KeyBindingEdit::KeyBindingEdit(QWidget* parent)
  : QPlainTextEdit(parent)
{
  setLineWrapMode(QPlainTextEdit::WidgetWidth);
  setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
  setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  setTabChangesFocus(true);

  connect(document()->documentLayout(), &QAbstractTextDocumentLayout::documentSizeChanged,
          this, &KeyBindingEdit::updateHeight);
  updateHeight();
}

QString KeyBindingEdit::keyText() const
{
  return toPlainText().trimmed();
}

void KeyBindingEdit::setKeyText(const QString& text)
{
  if (toPlainText() == text)
    return;
  const QSignalBlocker blocker(this);
  setPlainText(text);
  moveCursor(QTextCursor::End);
  updateHeight();
}

void KeyBindingEdit::setKeyValues(const QVariantList& values)
{
  setKeyText(displayKeyArray(values));
}

QSize KeyBindingEdit::sizeHint() const
{
  return QSize(240, height());
}

QSize KeyBindingEdit::minimumSizeHint() const
{
  return QSize(64, height());
}

void KeyBindingEdit::keyPressEvent(QKeyEvent* event)
{
  // Return applies the text like it did in the QLineEdit; it must not insert a
  // newline, because the list is a single comma separated line.
  if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
  {
    emit editingFinished();
    event->accept();
    return;
  }
  QPlainTextEdit::keyPressEvent(event);
}

void KeyBindingEdit::focusOutEvent(QFocusEvent* event)
{
  QPlainTextEdit::focusOutEvent(event);
  emit editingFinished();
}

void KeyBindingEdit::resizeEvent(QResizeEvent* event)
{
  QPlainTextEdit::resizeEvent(event);
  updateHeight();
}

void KeyBindingEdit::changeEvent(QEvent* event)
{
  QPlainTextEdit::changeEvent(event);
  if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange)
    updateHeight();
}

void KeyBindingEdit::updateHeight()
{
  if (m_updatingHeight)
    return;
  m_updatingHeight = true;

  // QPlainTextEdit keeps its text in a single block, so the block layout knows
  // exactly how many visual lines the wrapped list needs at the current width.
  // QTextDocument::size() is not reliable for plain text edits, so it must not
  // be used to size the widget.
  const QTextBlock block = document()->firstBlock();
  const int lines = block.layout() ? qMax(1, block.layout()->lineCount()) : 1;
  const int padding = 2 * (frameWidth() + qCeil(document()->documentMargin())) + 4;
  const int oneLine = fontMetrics().lineSpacing() + 2 * frameWidth() + 8;
  setFixedHeight(qMax(lines * fontMetrics().lineSpacing() + padding, oneLine));

  // Grow a little more if the style still reports a vertical scroll range, so
  // no key label can be cut off at the bottom edge.
  for (int pass = 0; pass < 4; ++pass)
  {
    const int overflow = verticalScrollBar()->maximum();
    if (overflow <= 0)
      break;
    setFixedHeight(height() + overflow);
  }

  m_updatingHeight = false;
}

}  // namespace SmoothScrollSettings
