/****************************************************************************
** Meta object code from reading C++ file 'pthreadpool.h'
**
** Created by: The Qt Meta Object Compiler version 68 (Qt 6.5.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../pthreadpool.h"
#include <QtCore/qmetatype.h>

#if __has_include(<QtCore/qtmochelpers.h>)
#include <QtCore/qtmochelpers.h>
#else
QT_BEGIN_MOC_NAMESPACE
#endif


#include <memory>

#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'pthreadpool.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 68
#error "This file was generated using the moc from 6.5.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {

#ifdef QT_MOC_HAS_STRINGDATA
struct qt_meta_stringdata_CLASSPthreadPool_PlateENDCLASS_t {};
static constexpr auto qt_meta_stringdata_CLASSPthreadPool_PlateENDCLASS = QtMocHelpers::stringData(
    "PthreadPool_Plate",
    "RecvMessFinished",
    "",
    "Plate_up_signal",
    "up",
    "RecvMess",
    "RecvPlate",
    "mysql*",
    "mysql",
    "license_plate",
    "formattedDateTime",
    "location"
);
#else  // !QT_MOC_HAS_STRING_DATA
struct qt_meta_stringdata_CLASSPthreadPool_PlateENDCLASS_t {
    uint offsetsAndSizes[24];
    char stringdata0[18];
    char stringdata1[17];
    char stringdata2[1];
    char stringdata3[16];
    char stringdata4[3];
    char stringdata5[9];
    char stringdata6[10];
    char stringdata7[7];
    char stringdata8[6];
    char stringdata9[14];
    char stringdata10[18];
    char stringdata11[9];
};
#define QT_MOC_LITERAL(ofs, len) \
    uint(sizeof(qt_meta_stringdata_CLASSPthreadPool_PlateENDCLASS_t::offsetsAndSizes) + ofs), len 
Q_CONSTINIT static const qt_meta_stringdata_CLASSPthreadPool_PlateENDCLASS_t qt_meta_stringdata_CLASSPthreadPool_PlateENDCLASS = {
    {
        QT_MOC_LITERAL(0, 17),  // "PthreadPool_Plate"
        QT_MOC_LITERAL(18, 16),  // "RecvMessFinished"
        QT_MOC_LITERAL(35, 0),  // ""
        QT_MOC_LITERAL(36, 15),  // "Plate_up_signal"
        QT_MOC_LITERAL(52, 2),  // "up"
        QT_MOC_LITERAL(55, 8),  // "RecvMess"
        QT_MOC_LITERAL(64, 9),  // "RecvPlate"
        QT_MOC_LITERAL(74, 6),  // "mysql*"
        QT_MOC_LITERAL(81, 5),  // "mysql"
        QT_MOC_LITERAL(87, 13),  // "license_plate"
        QT_MOC_LITERAL(101, 17),  // "formattedDateTime"
        QT_MOC_LITERAL(119, 8)   // "location"
    },
    "PthreadPool_Plate",
    "RecvMessFinished",
    "",
    "Plate_up_signal",
    "up",
    "RecvMess",
    "RecvPlate",
    "mysql*",
    "mysql",
    "license_plate",
    "formattedDateTime",
    "location"
};
#undef QT_MOC_LITERAL
#endif // !QT_MOC_HAS_STRING_DATA
} // unnamed namespace

Q_CONSTINIT static const uint qt_meta_data_CLASSPthreadPool_PlateENDCLASS[] = {

 // content:
      11,       // revision
       0,       // classname
       0,    0, // classinfo
       4,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       2,       // signalCount

 // signals: name, argc, parameters, tag, flags, initial metatype offsets
       1,    0,   38,    2, 0x06,    1 /* Public */,
       3,    1,   39,    2, 0x06,    2 /* Public */,

 // slots: name, argc, parameters, tag, flags, initial metatype offsets
       5,    0,   42,    2, 0x0a,    4 /* Public */,
       6,    4,   43,    2, 0x0a,    5 /* Public */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,    4,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 7, QMetaType::QString, QMetaType::QString, QMetaType::QString,    8,    9,   10,   11,

       0        // eod
};

Q_CONSTINIT const QMetaObject PthreadPool_Plate::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_CLASSPthreadPool_PlateENDCLASS.offsetsAndSizes,
    qt_meta_data_CLASSPthreadPool_PlateENDCLASS,
    qt_static_metacall,
    nullptr,
    qt_incomplete_metaTypeArray<qt_meta_stringdata_CLASSPthreadPool_PlateENDCLASS_t,
        // Q_OBJECT / Q_GADGET
        QtPrivate::TypeAndForceComplete<PthreadPool_Plate, std::true_type>,
        // method 'RecvMessFinished'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'Plate_up_signal'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<bool, std::false_type>,
        // method 'RecvMess'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'RecvPlate'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<mysql *, std::false_type>,
        QtPrivate::TypeAndForceComplete<QString, std::false_type>,
        QtPrivate::TypeAndForceComplete<QString, std::false_type>,
        QtPrivate::TypeAndForceComplete<QString, std::false_type>
    >,
    nullptr
} };

void PthreadPool_Plate::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<PthreadPool_Plate *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->RecvMessFinished(); break;
        case 1: _t->Plate_up_signal((*reinterpret_cast< std::add_pointer_t<bool>>(_a[1]))); break;
        case 2: _t->RecvMess(); break;
        case 3: _t->RecvPlate((*reinterpret_cast< std::add_pointer_t<mysql*>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[3])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[4]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
        case 3:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
            case 0:
                *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType::fromType< mysql* >(); break;
            }
            break;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (PthreadPool_Plate::*)();
            if (_t _q_method = &PthreadPool_Plate::RecvMessFinished; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (PthreadPool_Plate::*)(bool );
            if (_t _q_method = &PthreadPool_Plate::Plate_up_signal; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 1;
                return;
            }
        }
    }
}

const QMetaObject *PthreadPool_Plate::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *PthreadPool_Plate::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_CLASSPthreadPool_PlateENDCLASS.stringdata0))
        return static_cast<void*>(this);
    if (!strcmp(_clname, "QRunnable"))
        return static_cast< QRunnable*>(this);
    return QObject::qt_metacast(_clname);
}

int PthreadPool_Plate::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 4)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 4;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 4)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 4;
    }
    return _id;
}

// SIGNAL 0
void PthreadPool_Plate::RecvMessFinished()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void PthreadPool_Plate::Plate_up_signal(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}
QT_WARNING_POP
