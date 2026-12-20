#include "keydialog.h"
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <wincred.h>

static std::wstring target()
{
    return (qApp->applicationName() + "/KinopoiskAPI").toStdWString();
}
#endif

QString KeyDialog::read()
{
#ifdef Q_OS_WIN
    PCREDENTIALW entry = nullptr;
    if (!CredReadW(target().c_str(), CRED_TYPE_GENERIC, 0, &entry))
        return {};
    QString key = QString::fromUtf8(reinterpret_cast<char *>(entry->CredentialBlob),
                                    entry->CredentialBlobSize);
    CredFree(entry);
    return key;
#else
    return qApp->property("kpKey").toString();
#endif
}

// Пустое значение означает удаление. В Linux ключ остаётся только в памяти.
bool KeyDialog::store(const QString &key)
{
#ifdef Q_OS_WIN
    auto name = target();
    if (key.isEmpty())
        return CredDeleteW(name.c_str(), CRED_TYPE_GENERIC, 0) || GetLastError() == ERROR_NOT_FOUND;
    QByteArray bytes = key.toUtf8();
    CREDENTIALW entry{};
    entry.Type = CRED_TYPE_GENERIC;
    entry.TargetName = name.data();
    entry.CredentialBlob = reinterpret_cast<LPBYTE>(bytes.data());
    entry.CredentialBlobSize = DWORD(bytes.size());
    entry.Persist = CRED_PERSIST_LOCAL_MACHINE;
    return CredWriteW(&entry, 0);
#else
    qApp->setProperty("kpKey", key);
    return true;
#endif
}

bool KeyDialog::edit(QWidget *parent)
{
    QDialog dialog(parent);
    dialog.setWindowTitle("Ключ Кинопоиска");
    dialog.setMinimumWidth(420);
    auto layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(22, 20, 22, 20);
    layout->setSpacing(12);
    bool saved = !read().isEmpty();
    layout->addWidget(new QLabel(saved ? "Ключ уже задан. Можно заменить его или удалить." :
                                         "Вставьте ключ Kinopoisk API Unofficial", &dialog));
    auto input = new QLineEdit(&dialog);
    input->setEchoMode(QLineEdit::Password);
    input->setPlaceholderText(saved ? "Новый API-ключ" : "API-ключ");
    layout->addWidget(input);
#ifdef Q_OS_WIN
    layout->addWidget(new QLabel("Ключ сохранится в диспетчере учётных данных Windows.", &dialog));
#else
    layout->addWidget(new QLabel("Ключ будет доступен до закрытия приложения.", &dialog));
#endif
    auto buttons = new QDialogButtonBox(&dialog);
    auto save = buttons->addButton("Сохранить", QDialogButtonBox::AcceptRole);
    save->setObjectName("primary");
    save->setDefault(true);
    save->setEnabled(false);
    buttons->addButton("Отмена", QDialogButtonBox::RejectRole);
    QObject::connect(input, &QLineEdit::textChanged, &dialog, [save](QString value) {
        save->setEnabled(!value.trimmed().isEmpty());
    });
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    if (saved) {
        auto remove = buttons->addButton("Удалить", QDialogButtonBox::DestructiveRole);
        QObject::connect(remove, &QPushButton::clicked, &dialog, [&] {
            if (QMessageBox::question(&dialog, "Кинопоиск", "Удалить сохранённый ключ?") == QMessageBox::Yes) {
                input->clear();
                dialog.accept();
            }
        });
    }
    layout->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted)
        return false;
    QString key = input->text().trimmed();
    if (!store(key)) {
        QMessageBox::warning(parent, "Кинопоиск", "Не удалось изменить ключ.");
        return false;
    }
    return !key.isEmpty();
}
