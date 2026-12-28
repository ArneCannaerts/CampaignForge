#ifndef PORTRAIT_H
#define PORTRAIT_H

#include <QPixmap>

namespace cforge
{

class Character;

// A round portrait of a character. Players and NPCs get a face that is drawn from their race, class and
// name, so the same character always looks the same. A chosen icon goes first, enemies always have one.
QPixmap PortraitFor(const Character& character, int size);

} // namespace cforge

#endif // PORTRAIT_H
