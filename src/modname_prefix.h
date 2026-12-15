#ifndef NODELETE_MODNAME_PREFIX_H
#define NODELETE_MODNAME_PREFIX_H

#include <QString>

namespace nodelete {

// The exact tag, including brackets and capitalization.
QString noDeleteTag();

// The tag followed by one space: the prefix added to the mod name.
QString noDeletePrefix();

// Returns modName with exactly one "[NoDelete] " prefix. An existing tag at
// the start is never duplicated; a missing or repeated space after it is
// normalized to one space.
QString addNoDeletePrefix(const QString& modName);

// Removes a leading "[NoDelete] " prefix. A leading tag without the space is
// also removed together with any spaces directly after it. Names without the
// tag are returned unchanged, and a tag elsewhere in the name is untouched.
QString removeNoDeletePrefix(const QString& modName);

}  // namespace nodelete

#endif  // NODELETE_MODNAME_PREFIX_H
