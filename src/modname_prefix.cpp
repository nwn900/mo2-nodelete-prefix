#include "modname_prefix.h"

namespace nodelete {

namespace {

QString withoutLeadingSpaces(const QString& text)
{
  int firstKept = 0;
  while (firstKept < text.size() && text.at(firstKept) == QLatin1Char(' ')) {
    ++firstKept;
  }
  return text.mid(firstKept);
}

}  // namespace

QString noDeleteTag()
{
  return QStringLiteral("[NoDelete]");
}

QString noDeletePrefix()
{
  return QStringLiteral("[NoDelete] ");
}

QString addNoDeletePrefix(const QString& modName)
{
  const QString tag = noDeleteTag();
  if (!modName.startsWith(tag)) {
    return noDeletePrefix() + modName;
  }

  const QString remainder = withoutLeadingSpaces(modName.mid(tag.size()));
  return noDeletePrefix() + remainder;
}

QString removeNoDeletePrefix(const QString& modName)
{
  const QString prefix = noDeletePrefix();
  if (modName.startsWith(prefix)) {
    return modName.mid(prefix.size());
  }

  const QString tag = noDeleteTag();
  if (modName.startsWith(tag)) {
    return withoutLeadingSpaces(modName.mid(tag.size()));
  }

  return modName;
}

}  // namespace nodelete
