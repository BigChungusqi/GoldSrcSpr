#pragma once

#include <QDialog>

class ConfigDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ConfigDialog(QWidget *parent = nullptr);

    static void registerSprAssociation();
    static void unregisterSprAssociation();

signals:
    void clearRecentRequested();

private slots:
    void onRegister();
    void onUnregister();
    void onClearRecent();
};
