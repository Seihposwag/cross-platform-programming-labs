#pragma once
#include <QValidator>

class CodeValidator : public QValidator
{
public:
    using QValidator::QValidator;
    State validate(QString &text, int &position) const override;
};
