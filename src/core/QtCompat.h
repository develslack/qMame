#ifndef QTCOMPAT_H
#define QTCOMPAT_H

#include <QtGlobal>
#include <QTextStream>
#include <QStringList>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    #include <QStringConverter>
#endif

namespace QtCompat {

inline void setUtf8Encoding(QTextStream &stream)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    stream.setEncoding(QStringConverter::Utf8);
#else
    stream.setCodec("UTF-8");
#endif
}

inline QStringList splitSkippingEmpty(const QString &str, QChar sep)
{
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    return str.split(sep, Qt::SkipEmptyParts);
#else
    return str.split(sep, QString::SkipEmptyParts);
#endif
}

} // namespace QtCompat

#endif // QTCOMPAT_H
