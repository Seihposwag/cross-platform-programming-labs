#include "codevalidator.h"

QValidator::State CodeValidator::validate(QString &text, int &) const
{
    if (text.size() > 7)
        return Invalid;
    for (int i = 0; i < text.size(); ++i) {
        QChar c = text.at(i);
        if (i < 2) {
            if (c >= 'a' && c <= 'z')
                text[i] = c.toUpper();
            else if (c < 'A' || c > 'Z')
                return Invalid;
        } else if (i == 2) {
            if (c != '-')
                return Invalid;
        } else if (c < '0' || c > '9') {
            return Invalid;
        }
    }
    return text.size() == 7 ? Acceptable : Intermediate;
}
