// Unit tests for the pure mod-name prefix rules.

#include "modname_prefix.h"

#include <QCoreApplication>
#include <QString>
#include <QTextStream>

namespace {

int g_checks = 0;
int g_failures = 0;

void checkEqual(const QString& actual, const QString& expected, const QString& label)
{
  ++g_checks;
  if (actual != expected) {
    ++g_failures;
    QTextStream(stderr) << "FAIL: " << label << "\n  expected: [" << expected
                        << "]\n  actual:   [" << actual << "]\n";
  }
}

void checkTrue(bool condition, const QString& label)
{
  ++g_checks;
  if (!condition) {
    ++g_failures;
    QTextStream(stderr) << "FAIL: " << label << "\n";
  }
}

void testAddsTagAndSpace()
{
  checkEqual(nodelete::addNoDeletePrefix(QStringLiteral("SkyUI")),
             QStringLiteral("[NoDelete] SkyUI"), "adds [NoDelete] and one space");
  checkEqual(nodelete::addNoDeletePrefix(QStringLiteral("A Mod (v1.2)")),
             QStringLiteral("[NoDelete] A Mod (v1.2)"), "keeps the rest of the name");
  checkEqual(nodelete::addNoDeletePrefix(QStringLiteral("Mód — 日本語")),
             QStringLiteral("[NoDelete] Mód — 日本語"), "keeps non-ASCII names");
}

void testDoesNotDuplicatePrefix()
{
  checkEqual(nodelete::addNoDeletePrefix(QStringLiteral("[NoDelete] SkyUI")),
             QStringLiteral("[NoDelete] SkyUI"), "already-prefixed name is unchanged");
  checkEqual(nodelete::addNoDeletePrefix(QStringLiteral("[NoDelete]SkyUI")),
             QStringLiteral("[NoDelete] SkyUI"), "missing space after tag is repaired");
  checkEqual(nodelete::addNoDeletePrefix(QStringLiteral("[NoDelete]   SkyUI")),
             QStringLiteral("[NoDelete] SkyUI"), "extra spaces after tag are normalized");
  checkEqual(nodelete::addNoDeletePrefix(QStringLiteral("[NoDelete]")),
             QStringLiteral("[NoDelete] "), "bare tag gets the separating space");
}

void testEmptyName()
{
  checkEqual(nodelete::addNoDeletePrefix(QString()), QStringLiteral("[NoDelete] "),
             "empty name becomes tag plus space");
}

void testRemovesPrefix()
{
  checkEqual(nodelete::removeNoDeletePrefix(QStringLiteral("[NoDelete] SkyUI")),
             QStringLiteral("SkyUI"), "removes tag and one separating space");
  checkEqual(nodelete::removeNoDeletePrefix(QStringLiteral("[NoDelete]SkyUI")),
             QStringLiteral("SkyUI"), "removes tag without a space");
  checkEqual(nodelete::removeNoDeletePrefix(QStringLiteral("[NoDelete]  SkyUI")),
             QStringLiteral(" SkyUI"), "removes only the prefix's own space");
  checkEqual(nodelete::removeNoDeletePrefix(QStringLiteral("SkyUI")),
             QStringLiteral("SkyUI"), "name without prefix is unchanged");
  checkEqual(nodelete::removeNoDeletePrefix(QStringLiteral("Mod [NoDelete] Tag")),
             QStringLiteral("Mod [NoDelete] Tag"), "tag in the middle is untouched");
  checkEqual(nodelete::removeNoDeletePrefix(QStringLiteral("[nodelete] SkyUI")),
             QStringLiteral("[nodelete] SkyUI"), "tag matching is case-sensitive");
}

void testRoundTrip()
{
  const QStringList names{
      QStringLiteral("SkyUI"),
      QStringLiteral("A Mod (v1.2)"),
      QStringLiteral("Mód — 日本語"),
      QStringLiteral("  leading space preserved"),
  };

  for (const QString& name : names) {
    const QString once = nodelete::addNoDeletePrefix(name);
    checkEqual(nodelete::removeNoDeletePrefix(once), name,
               QStringLiteral("remove undoes add: ") + name);
    checkTrue(once.startsWith(QStringLiteral("[NoDelete] ")),
              QStringLiteral("result starts with exact prefix: ") + name);
  }
}

}  // namespace

int main(int argc, char** argv)
{
  QCoreApplication app(argc, argv);

  testAddsTagAndSpace();
  testDoesNotDuplicatePrefix();
  testEmptyName();
  testRemovesPrefix();
  testRoundTrip();

  QTextStream(stdout) << g_checks << " checks, " << g_failures << " failures\n";
  return g_failures == 0 ? 0 : 1;
}
