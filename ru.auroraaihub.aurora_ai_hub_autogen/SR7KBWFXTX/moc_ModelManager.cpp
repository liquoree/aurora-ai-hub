/****************************************************************************
** Meta object code from reading C++ file 'ModelManager.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.6.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../core/models/ModelManager.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ModelManager.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.6.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
struct qt_meta_stringdata_ModelManager_t {
    QByteArrayData data[22];
    char stringdata0[240];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_ModelManager_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_ModelManager_t qt_meta_stringdata_ModelManager = {
    {
QT_MOC_LITERAL(0, 0, 12), // "ModelManager"
QT_MOC_LITERAL(1, 13, 13), // "modelsChanged"
QT_MOC_LITERAL(2, 27, 0), // ""
QT_MOC_LITERAL(3, 28, 13), // "importChanged"
QT_MOC_LITERAL(4, 42, 14), // "messageChanged"
QT_MOC_LITERAL(5, 57, 14), // "importFinished"
QT_MOC_LITERAL(6, 72, 7), // "success"
QT_MOC_LITERAL(7, 80, 2), // "id"
QT_MOC_LITERAL(8, 83, 20), // "verificationFinished"
QT_MOC_LITERAL(9, 104, 10), // "importFile"
QT_MOC_LITERAL(10, 115, 3), // "url"
QT_MOC_LITERAL(11, 119, 12), // "cancelImport"
QT_MOC_LITERAL(12, 132, 11), // "removeModel"
QT_MOC_LITERAL(13, 144, 9), // "togglePin"
QT_MOC_LITERAL(14, 154, 12), // "recoverIndex"
QT_MOC_LITERAL(15, 167, 6), // "models"
QT_MOC_LITERAL(16, 174, 9), // "importing"
QT_MOC_LITERAL(17, 184, 8), // "progress"
QT_MOC_LITERAL(18, 193, 10), // "importName"
QT_MOC_LITERAL(19, 204, 9), // "errorText"
QT_MOC_LITERAL(20, 214, 10), // "statusText"
QT_MOC_LITERAL(21, 225, 14) // "recoveryNeeded"

    },
    "ModelManager\0modelsChanged\0\0importChanged\0"
    "messageChanged\0importFinished\0success\0"
    "id\0verificationFinished\0importFile\0"
    "url\0cancelImport\0removeModel\0togglePin\0"
    "recoverIndex\0models\0importing\0progress\0"
    "importName\0errorText\0statusText\0"
    "recoveryNeeded"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_ModelManager[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
      10,   14, // methods
       7,   88, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       5,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   64,    2, 0x06 /* Public */,
       3,    0,   65,    2, 0x06 /* Public */,
       4,    0,   66,    2, 0x06 /* Public */,
       5,    2,   67,    2, 0x06 /* Public */,
       8,    2,   72,    2, 0x06 /* Public */,

 // methods: name, argc, parameters, tag, flags
       9,    1,   77,    2, 0x02 /* Public */,
      11,    0,   80,    2, 0x02 /* Public */,
      12,    1,   81,    2, 0x02 /* Public */,
      13,    1,   84,    2, 0x02 /* Public */,
      14,    0,   87,    2, 0x02 /* Public */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool, QMetaType::QString,    6,    7,
    QMetaType::Void, QMetaType::QString, QMetaType::Bool,    7,    6,

 // methods: parameters
    QMetaType::Bool, QMetaType::QUrl,   10,
    QMetaType::Void,
    QMetaType::Bool, QMetaType::QString,    7,
    QMetaType::Bool, QMetaType::QString,    7,
    QMetaType::Bool,

 // properties: name, type, flags
      15, QMetaType::QVariantList, 0x00495001,
      16, QMetaType::Bool, 0x00495001,
      17, QMetaType::Double, 0x00495001,
      18, QMetaType::QString, 0x00495001,
      19, QMetaType::QString, 0x00495001,
      20, QMetaType::QString, 0x00495001,
      21, QMetaType::Bool, 0x00495001,

 // properties: notify_signal_id
       0,
       1,
       1,
       1,
       2,
       2,
       2,

       0        // eod
};

void ModelManager::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        ModelManager *_t = static_cast<ModelManager *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->modelsChanged(); break;
        case 1: _t->importChanged(); break;
        case 2: _t->messageChanged(); break;
        case 3: _t->importFinished((*reinterpret_cast< bool(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 4: _t->verificationFinished((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< bool(*)>(_a[2]))); break;
        case 5: { bool _r = _t->importFile((*reinterpret_cast< const QUrl(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = _r; }  break;
        case 6: _t->cancelImport(); break;
        case 7: { bool _r = _t->removeModel((*reinterpret_cast< const QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = _r; }  break;
        case 8: { bool _r = _t->togglePin((*reinterpret_cast< const QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = _r; }  break;
        case 9: { bool _r = _t->recoverIndex();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = _r; }  break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (ModelManager::*_t)();
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&ModelManager::modelsChanged)) {
                *result = 0;
                return;
            }
        }
        {
            typedef void (ModelManager::*_t)();
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&ModelManager::importChanged)) {
                *result = 1;
                return;
            }
        }
        {
            typedef void (ModelManager::*_t)();
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&ModelManager::messageChanged)) {
                *result = 2;
                return;
            }
        }
        {
            typedef void (ModelManager::*_t)(bool , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&ModelManager::importFinished)) {
                *result = 3;
                return;
            }
        }
        {
            typedef void (ModelManager::*_t)(const QString & , bool );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&ModelManager::verificationFinished)) {
                *result = 4;
                return;
            }
        }
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty) {
        ModelManager *_t = static_cast<ModelManager *>(_o);
        Q_UNUSED(_t)
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< QVariantList*>(_v) = _t->models(); break;
        case 1: *reinterpret_cast< bool*>(_v) = _t->importing(); break;
        case 2: *reinterpret_cast< double*>(_v) = _t->progress(); break;
        case 3: *reinterpret_cast< QString*>(_v) = _t->importName(); break;
        case 4: *reinterpret_cast< QString*>(_v) = _t->errorText(); break;
        case 5: *reinterpret_cast< QString*>(_v) = _t->statusText(); break;
        case 6: *reinterpret_cast< bool*>(_v) = _t->recoveryNeeded(); break;
        default: break;
        }
    } else if (_c == QMetaObject::WriteProperty) {
    } else if (_c == QMetaObject::ResetProperty) {
    }
#endif // QT_NO_PROPERTIES
}

const QMetaObject ModelManager::staticMetaObject = {
    { &QObject::staticMetaObject, qt_meta_stringdata_ModelManager.data,
      qt_meta_data_ModelManager,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *ModelManager::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *ModelManager::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_ModelManager.stringdata0))
        return static_cast<void*>(const_cast< ModelManager*>(this));
    return QObject::qt_metacast(_clname);
}

int ModelManager::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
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
        _id -= 7;
    } else if (_c == QMetaObject::QueryPropertyDesignable) {
        _id -= 7;
    } else if (_c == QMetaObject::QueryPropertyScriptable) {
        _id -= 7;
    } else if (_c == QMetaObject::QueryPropertyStored) {
        _id -= 7;
    } else if (_c == QMetaObject::QueryPropertyEditable) {
        _id -= 7;
    } else if (_c == QMetaObject::QueryPropertyUser) {
        _id -= 7;
    }
#endif // QT_NO_PROPERTIES
    return _id;
}

// SIGNAL 0
void ModelManager::modelsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, Q_NULLPTR);
}

// SIGNAL 1
void ModelManager::importChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, Q_NULLPTR);
}

// SIGNAL 2
void ModelManager::messageChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, Q_NULLPTR);
}

// SIGNAL 3
void ModelManager::importFinished(bool _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void ModelManager::verificationFinished(const QString & _t1, bool _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}
QT_END_MOC_NAMESPACE
