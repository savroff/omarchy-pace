#pragma once

#include <QObject>
#include <QVariantMap>

class FilePicker : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual void choose() = 0;
signals:
    void picked(const QString &path);
    void failed(const QString &message);
};

class PortalFilePicker : public FilePicker {
    Q_OBJECT
public:
    explicit PortalFilePicker(QObject *parent = nullptr);
    void choose() override;
private slots:
    void response(uint code, const QVariantMap &results);
private:
    bool listen(const QString &handle);
    void clear();
    QString m_handle;
};
