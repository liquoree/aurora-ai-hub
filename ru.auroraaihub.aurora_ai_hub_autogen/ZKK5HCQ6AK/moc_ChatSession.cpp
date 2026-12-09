/****************************************************************************
** Meta object code from reading C++ file 'ChatSession.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.6.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../core/chat/ChatSession.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ChatSession.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.6.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
struct qt_meta_stringdata_ChatSession_t {
    QByteArrayData data[22];
    char stringdata0[230];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_ChatSession_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_ChatSession_t qt_meta_stringdata_ChatSession = {
    {
QT_MOC_LITERAL(0, 0, 11), // "ChatSession"
QT_MOC_LITERAL(1, 12, 7), // "changed"
QT_MOC_LITERAL(2, 20, 0), // ""
QT_MOC_LITERAL(3, 21, 10), // "startModel"
QT_MOC_LITERAL(4, 32, 2), // "id"
QT_MOC_LITERAL(5, 35, 9), // "stopModel"
QT_MOC_LITERAL(6, 45, 10), // "createChat"
QT_MOC_LITERAL(7, 56, 7), // "modelId"
QT_MOC_LITERAL(8, 64, 11), // "sendMessage"
QT_MOC_LITERAL(9, 76, 6), // "chatId"
QT_MOC_LITERAL(10, 83, 4), // "text"
QT_MOC_LITERAL(11, 88, 9), // "saveDraft"
QT_MOC_LITERAL(12, 98, 16), // "cancelGeneration"
QT_MOC_LITERAL(13, 115, 11), // "removeModel"
QT_MOC_LITERAL(14, 127, 15), // "contextMessages"
QT_MOC_LITERAL(15, 143, 16), // "saveSystemPrompt"
QT_MOC_LITERAL(16, 160, 6), // "prompt"
QT_MOC_LITERAL(17, 167, 8), // "snapshot"
QT_MOC_LITERAL(18, 176, 13), // "activeModelId"
QT_MOC_LITERAL(19, 190, 16), // "generatingChatId"
QT_MOC_LITERAL(20, 207, 9), // "errorText"
QT_MOC_LITERAL(21, 217, 12) // "systemPrompt"

    },
    "ChatSession\0changed\0\0startModel\0id\0"
    "stopModel\0createChat\0modelId\0sendMessage\0"
    "chatId\0text\0saveDraft\0cancelGeneration\0"
    "removeModel\0contextMessages\0"
    "saveSystemPrompt\0prompt\0snapshot\0"
    "activeModelId\0generatingChatId\0errorText\0"
    "systemPrompt"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_ChatSession[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
      10,   14, // methods
       5,   96, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   64,    2, 0x06 /* Public */,

 // methods: name, argc, parameters, tag, flags
       3,    1,   65,    2, 0x02 /* Public */,
       5,    1,   68,    2, 0x02 /* Public */,
       6,    1,   71,    2, 0x02 /* Public */,
       8,    2,   74,    2, 0x02 /* Public */,
      11,    2,   79,    2, 0x02 /* Public */,
      12,    1,   84,    2, 0x02 /* Public */,
      13,    1,   87,    2, 0x02 /* Public */,
      14,    1,   90,    2, 0x02 /* Public */,
      15,    1,   93,    2, 0x02 /* Public */,

 // signals: parameters
    QMetaType::Void,

 // methods: parameters
    QMetaType::Bool, QMetaType::QString,    4,
    QMetaType::Bool, QMetaType::QString,    4,
    QMetaType::QString, QMetaType::QString,    7,
    QMetaType::Bool, QMetaType::QString, QMetaType::QString,    9,   10,
    QMetaType::Bool, QMetaType::QString, QMetaType::QString,    9,   10,
    QMetaType::Bool, QMetaType::QString,    9,
    QMetaType::Bool, QMetaType::QString,    4,
    QMetaType::QVariantList, QMetaType::QString,    4,
    QMetaType::Bool, QMetaType::QString,   16,

 // properties: name, type, flags
      17, QMetaType::QVariantMap, 0x00495001,
      18, QMetaType::QString, 0x00495001,
      19, QMetaType::QString, 0x00495001,
      20, QMetaType::QString, 0x00495001,
      21, QMetaType::QString, 0x00495001,

 // properties: notify_signal_id
       0,
       0,
       0,
       0,
       0,

       0        // eod
};

void ChatSession::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        ChatSession *_t = static_cast<ChatSession *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->changed(); break;
        case 1: { bool _r = _t->startModel((*reinterpret_cast< const QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = _r; }  break;
        case 2: { bool _r = _t->stopModel((*reinterpret_cast< const QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = _r; }  break;
        case 3: { QString _r = _t->createChat((*reinterpret_cast< const QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QString*>(_a[0]) = _r; }  break;
        case 4: { bool _r = _t->sendMessage((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = _r; }  break;
        case 5: { bool _r = _t->saveDraft((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = _r; }  break;
        case 6: { bool _r = _t->cancelGeneration((*reinterpret_cast< const QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = _r; }  break;
        case 7: { bool _r = _t->removeModel((*reinterpret_cast< const QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = _r; }  break;
        case 8: { QVariantList _r = _t->contextMessages((*reinterpret_cast< const QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = _r; }  break;
        case 9: { bool _r = _t->saveSystemPrompt((*reinterpret_cast< const QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = _r; }  break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (ChatSession::*_t)();
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&ChatSession::changed)) {
                *result = 0;
                return;
            }
        }
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty) {
        ChatSession *_t = static_cast<ChatSession *>(_o);
        Q_UNUSED(_t)
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< QVariantMap*>(_v) = _t->snapshot(); break;
        case 1: *reinterpret_cast< QString*>(_v) = _t->activeModelId(); break;
        case 2: *reinterpret_cast< QString*>(_v) = _t->generatingChatId(); break;
        case 3: *reinterpret_cast< QString*>(_v) = _t->errorText(); break;
        case 4: *reinterpret_cast< QString*>(_v) = _t->systemPrompt(); break;
        default: break;
        }
    } else if (_c == QMetaObject::WriteProperty) {
    } else if (_c == QMetaObject::ResetProperty) {
    }
#endif // QT_NO_PROPERTIES
}

const QMetaObject ChatSession::staticMetaObject = {
    { &QObject::staticMetaObject, qt_meta_stringdata_ChatSession.data,
      qt_meta_data_ChatSession,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *ChatSession::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *ChatSession::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_ChatSession.stringdata0))
        return static_cast<void*>(const_cast< ChatSession*>(this));
    return QObject::qt_metacast(_clname);
}

int ChatSession::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 10)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 10;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 10)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 10;
    }
#ifndef QT_NO_PROPERTIES
   else if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 5;
    } else if (_c == QMetaObject::QueryPropertyDesignable) {
        _id -= 5;
    } else if (_c == QMetaObject::QueryPropertyScriptable) {
        _id -= 5;
    } else if (_c == QMetaObject::QueryPropertyStored) {
        _id -= 5;
    } else if (_c == QMetaObject::QueryPropertyEditable) {
        _id -= 5;
    } else if (_c == QMetaObject::QueryPropertyUser) {
        _id -= 5;
    }
#endif // QT_NO_PROPERTIES
    return _id;
}

// SIGNAL 0
void ChatSession::changed()
{
    QMetaObject::activate(this, &staticMetaObject, 0, Q_NULLPTR);
}
QT_END_MOC_NAMESPACE
