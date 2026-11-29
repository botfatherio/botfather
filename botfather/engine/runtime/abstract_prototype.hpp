#ifndef BFP_ENGINE_PROTOTYPES_ABSTRACT_PROTOTYPE_H
#define BFP_ENGINE_PROTOTYPES_ABSTRACT_PROTOTYPE_H

#include <QObject>
#include <QScriptEngine>
#include <QScriptable>

class AbstractPrototype : public QObject, public QScriptable {
    Q_OBJECT

   public:
    AbstractPrototype(QObject* parent = nullptr);

    // Inheriting classes must implement a static constructor method with this
    // signature: static QScriptValue constructor(QScriptContext *context,
    // QScriptEngine *engine) Some notes about it: Note: Returning
    // context->thisObject(); when context->isCalledAsConstructor() is "true"
    // (as recommended by Qt) leaves us with an qobject that can't be casted to
    // QSize anymore. Note: Returning a value here allows us to cast the
    // resulting QScriptValue to both QSize values AND pointers!

    // Note about the static constructor function:
    // Currently, to obtain a pointer to the bot instance, we cast the script
    // engines parent to a Bot*. Declaring the constructor as a method doesn't
    // work, as the script engine newFunction method expects a specific function
    // signature, which methods don't have. But there is an alternative to
    // casting the engines parent: We could declare the constructor using
    // std::function and define it's implementation in the prototypes "real"
    // class constructor. A prototype constructor defined this way can access
    // the prototypes properties (including the bot instance) why having the
    // signature expected by the script engines newFunction method.

    // Note about getter and setter methods:
    // Since the data is not to be modified, it's OK to cast to a value instead
    // of a pointer.

    Q_INVOKABLE virtual QString toString() const = 0;

    static bool isQColor(QScriptValue value);
    static bool isQPoint(QScriptValue value);
    static bool isQSize(QScriptValue value);
    static bool isQRect(QScriptValue value);

    static QColor toQColor(QScriptValue value);
    static QSize toQSize(QScriptValue value);
};

#define REGISTER_PROTO(ENGINE_PTR, PROTO_CLS, TYPE_CLS, TYPE_CLS_NAME)        \
    {                                                                         \
        static const QScriptEngine::QObjectWrapOptions wrap_options =         \
            QScriptEngine::ExcludeSuperClassContents |                        \
            QScriptEngine::ExcludeDeleteLater | QScriptEngine::ExcludeSlots | \
            QScriptEngine::PreferExistingWrapperObject |                      \
            QScriptEngine::SkipMethodsInEnumeration;                          \
        PROTO_CLS* prototype = new PROTO_CLS(ENGINE_PTR);                     \
        QScriptValue js_prototype = ENGINE_PTR->newQObject(                   \
            prototype, QScriptEngine::QtOwnership, wrap_options);             \
        QScriptValue js_constructor =                                         \
            ENGINE_PTR->newFunction(PROTO_CLS::constructor, js_prototype);    \
        ENGINE_PTR->setDefaultPrototype(qMetaTypeId<TYPE_CLS>(),              \
                                        js_prototype);                        \
        ENGINE_PTR->globalObject().setProperty(QString(TYPE_CLS_NAME),        \
                                               js_constructor);               \
    }

#define NO_MATCHING_CTOR(cls_name, docs_url)                              \
    QString message =                                                     \
        QString("No matching constructor for initialization of '%1'. %2") \
            .arg(QString(cls_name))                                       \
            .arg(QString(docs_url));                                      \
    return context->throwError(QScriptContext::SyntaxError, message);

#define RANGE_ERROR(CONTEXT, TEXT) \
    CONTEXT->throwError(QScriptContext::RangeError, QString(TEXT));

#define MB_ARRAY(object, object_name)                                      \
    {                                                                      \
        if (!object.isArray()) {                                           \
            QString message =                                              \
                QString("%1 must be an array.").arg(QString(object_name)); \
            return engine()->currentContext()->throwError(                 \
                QScriptContext::TypeError, message);                       \
        }                                                                  \
    }

#define MB_NOT_NULL(object, object_name)                                   \
    {                                                                      \
        if (object.isNull()) {                                             \
            QString message =                                              \
                QString("%1 must not be null.").arg(QString(object_name)); \
            return engine()->currentContext()->throwError(                 \
                QScriptContext::TypeError, message);                       \
        }                                                                  \
    }

#define MB_SMALLER(image1, image2, image1_name, image2_name)         \
    {                                                                \
        if (image1.height() >= image2.height() ||                    \
            image1.width() >= image2.width()) {                      \
            QString message = QString("%1 must be smaller than %2.") \
                                  .arg(QString(image1_name))         \
                                  .arg(QString(image2_name));        \
            return engine()->currentContext()->throwError(           \
                QScriptContext::TypeError, message);                 \
        }                                                            \
    }

#define MB_SAME_SIZE(image1, image2, image1_name, image2_name)              \
    {                                                                       \
        if (image1.height() != image2.height() ||                           \
            image1.width() != image2.width()) {                             \
            QString message = QString("%1 and %2 must have the same size.") \
                                  .arg(QString(image1_name))                \
                                  .arg(QString(image2_name));               \
            return engine()->currentContext()->throwError(                  \
                QScriptContext::TypeError, message);                        \
        }                                                                   \
    }

#define MB_FOUND(match, match_name)                                           \
    {                                                                         \
        if (!match.isValid()) {                                               \
            QString message =                                                 \
                QString("%1 must have been found.").arg(QString(match_name)); \
            return engine()->currentContext()->throwError(                    \
                QScriptContext::TypeError, message);                          \
        }                                                                     \
    }

#endif  // BFP_ENGINE_PROTOTYPES_ABSTRACT_PROTOTYPE_H
