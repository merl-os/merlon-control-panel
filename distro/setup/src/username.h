#pragma once

#include <QString>

/** What the name of an account may be. The assistant and its helper ask the same. */
namespace UserName
{
enum class Problem {
    None,
    Empty,
    TooLong,
    BadStart, // it has to start with a letter
    BadCharacter,
    Taken, // by the system
};
Problem check(const QString &name);
/** "Álvaro Núñez" → "alvaro": the first name, as Windows does. */
QString suggest(const QString &fullName);
/** A name for the computer: letters, figures and hyphens, and none at the ends. */
bool isHostName(const QString &name);
}
