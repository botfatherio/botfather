#include "image_prototype.hpp"

#include <QDebug>

#include "../engine.hpp"
#include "../vision/vision.hpp"

#define THIS_IMAGE() qscriptvalue_cast<QImage>(thisObject())
#define THIS_IMAGE_P() qscriptvalue_cast<QImage*>(thisObject())

namespace {

QImage withoutAlphaChannel(const QImage& image) {
    return image.convertToFormat(QImage::Format_RGB32);
}

}  // namespace

QScriptValue ImagePrototype::constructor(QScriptContext* context,
                                         QScriptEngine* engine) {
    // Instead of casting the engines parent to a Bot* we could expose required
    // bot functionality via the HelperAPI to engine and call it from here.
    Engine* bot = qobject_cast<Engine*>(engine->parent());
    Q_ASSERT(bot);

    // new Image();
    if (context->argumentCount() == 0) {
        QImage image;
        engine->reportAdditionalMemoryCost(ImageSizeInBytes(image));
        return engine->toScriptValue(QImage());
    }

    // new Image(filepath);
    if (context->argumentCount() == 1 && context->argument(0).isString()) {
        QString filepath = context->argument(0).toString();
        QString absolute_path = bot->normalisePath(filepath);

        QImage image;
        if (!image.load(absolute_path)) {
            QString message =
                QString("can't load image from path %1").arg(absolute_path);
            return context->throwError(QScriptContext::TypeError, message);
        }

        engine->reportAdditionalMemoryCost(ImageSizeInBytes(image));
        return engine->toScriptValue(image);
    }

    // new Image(new Size());
    if (context->argumentCount() == 1 && isQSize(context->argument(0))) {
        QSize size = qscriptvalue_cast<QSize>(context->argument(0));
        QImage image(size, QImage::Format_RGB32);

        engine->reportAdditionalMemoryCost(ImageSizeInBytes(image));
        return engine->toScriptValue(image);
    }

    // new Image(new Size(), new Color());
    if (context->argumentCount() == 2 && isQSize(context->argument(0)) &&
        isQColor(context->argument(1))) {
        QSize size = toQSize(context->argument(0));
        QColor color = toQColor(context->argument(1));
        QImage image(size, QImage::Format_RGB32);
        image.fill(color);

        engine->reportAdditionalMemoryCost(ImageSizeInBytes(image));
        return engine->toScriptValue(image);
    }

    NO_MATCHING_CTOR("Image", IMAGE_PROTOTYPE_DOCS)
}

bool ImagePrototype::isNull() const { return THIS_IMAGE().isNull(); }

bool ImagePrototype::hasAlphaChannel() const {
    return THIS_IMAGE().hasAlphaChannel();
}

int ImagePrototype::getWidth() const { return THIS_IMAGE().width(); }

int ImagePrototype::getHeight() const { return THIS_IMAGE().height(); }

QSize ImagePrototype::getSize() const { return THIS_IMAGE().size(); }

void ImagePrototype::load(const QString& filepath) {
    Engine* bot = qobject_cast<Engine*>(engine()->parent());
    Q_ASSERT(bot);
    QString absolute_path = bot->normalisePath(filepath);

    if (!THIS_IMAGE_P()->load(absolute_path)) {
        QString message =
            QString("can't load image from path %1").arg(absolute_path);
        context()->throwError(QScriptContext::TypeError, message);
        return void();
    }
}

void ImagePrototype::save(const QString& filepath) {
    Engine* bot = qobject_cast<Engine*>(engine()->parent());
    Q_ASSERT(bot);
    QString absolute_path = bot->normalisePath(filepath);
    THIS_IMAGE().save(absolute_path);
}

void ImagePrototype::fill(const QColor& color) { THIS_IMAGE_P()->fill(color); }

QColor ImagePrototype::getPixelColor(const QPoint& position) const {
    return THIS_IMAGE().pixelColor(position);
}

void ImagePrototype::setPixelColor(const QPoint& position,
                                   const QColor& color) {
    THIS_IMAGE_P()->setPixelColor(position, color);
}

QImage ImagePrototype::copy(const QRect& sub_area) {
    QImage copy = THIS_IMAGE().copy(sub_area);
    engine()->reportAdditionalMemoryCost(ImageSizeInBytes(copy));
    return copy;
}

QImage ImagePrototype::mirrored(bool horizontally, bool vertically) {
    QImage mirrored = THIS_IMAGE().mirrored(horizontally, vertically);
    engine()->reportAdditionalMemoryCost(ImageSizeInBytes(mirrored));
    return mirrored;
}

QImage ImagePrototype::grayed() {
    QImage grayed = THIS_IMAGE().convertToFormat(QImage::Format_Grayscale8);
    engine()->reportAdditionalMemoryCost(ImageSizeInBytes(grayed));
    return grayed;
}

QImage ImagePrototype::createMaskFromColor(const QColor& color) {
    QImage mask =
        THIS_IMAGE().createMaskFromColor(color.rgb(), Qt::MaskOutColor);
    engine()->reportAdditionalMemoryCost(ImageSizeInBytes(mask));
    return mask;
}

QImage ImagePrototype::createMaskFromAlpha() {
    QImage mask = THIS_IMAGE().createAlphaMask();
    mask.invertPixels();
    engine()->reportAdditionalMemoryCost(ImageSizeInBytes(mask));
    return mask;
}

QImage ImagePrototype::isolateColorRange(const QColor& min, const QColor& max,
                                         bool keep_color) {
    if (THIS_IMAGE().isNull()) {
        context()->throwError(QScriptContext::TypeError,
                              "The image must not be null.");
        return QImage();
    }

    cv::Mat image_mat = Vision::qimageToBGRMat(THIS_IMAGE());
    cv::Scalar min_hsv(min.hsvHue() / 2, min.hsvSaturation(), min.value());
    cv::Scalar max_hsv(max.hsvHue() / 2, max.hsvSaturation(), max.value());
    cv::Mat result_mat =
        Vision::isolateColor(image_mat, min_hsv, max_hsv, keep_color);

    QImage result = Vision::cvMatToQImage(result_mat);
    image_mat.release();
    result_mat.release();

    engine()->reportAdditionalMemoryCost(ImageSizeInBytes(result));
    return result;
}

int ImagePrototype::countDifferentPixels(const QImage& other_image) const {
    if (THIS_IMAGE().isNull() || other_image.isNull()) {
        context()->throwError(QScriptContext::TypeError,
                              "Both images must not be null.");
        return int();
    }
    if (THIS_IMAGE().size() != other_image.size()) {
        context()->throwError(QScriptContext::TypeError,
                              "Both images must have the same size.");
        return int();
    }

    cv::Mat image_1 = Vision::qimageToBGRMat(THIS_IMAGE());
    cv::Mat image_2 = Vision::qimageToBGRMat(other_image);

    double count = Vision::countDifferentPixels(image_1, image_2);

    image_1.release();
    image_2.release();

    return count;
}

double ImagePrototype::pixelEquality(const QImage& other_image) const {
    if (THIS_IMAGE().isNull() || other_image.isNull()) {
        context()->throwError(QScriptContext::TypeError,
                              "Both images must not be null.");
        return double();
    }
    if (THIS_IMAGE().size() != other_image.size()) {
        context()->throwError(QScriptContext::TypeError,
                              "Both images must have the same size.");
        return double();
    }

    cv::Mat image_1 = Vision::qimageToBGRMat(THIS_IMAGE());
    cv::Mat image_2 = Vision::qimageToBGRMat(other_image);

    int total_pixels = THIS_IMAGE().width() * THIS_IMAGE().height();
    int equal_pixels =
        total_pixels - Vision::countDifferentPixels(image_1, image_2);

    image_1.release();
    image_2.release();

    return static_cast<double>(equal_pixels) / total_pixels;
}

QScriptValue ImagePrototype::findMaskedMatches(const QImage& tpl,
                                               const QImage& mask,
                                               double threshold,
                                               int max_matches) const {
    QImage image = THIS_IMAGE();
    MUST_BE_NOT_NULL(image, "image");
    MUST_BE_NOT_NULL(tpl, "tpl");
    MUST_BE_NOT_NULL(mask, "mask");
    MUST_BE_SMALLER(tpl, image, "tpl", "image");
    MUST_BE_SAME_SIZE(tpl, mask, "tpl", "mask");

    cv::Mat ref_mat = Vision::qimageToBGRMat(withoutAlphaChannel(image));
    cv::Mat tpl_mat = Vision::qimageToBGRMat(withoutAlphaChannel(tpl));
    cv::Mat msk_mat = Vision::qimageToBGRMat(withoutAlphaChannel(mask));

    QVector<Match> matches = Vision::findMaskedMatches(
        ref_mat, tpl_mat, msk_mat, threshold, max_matches);

    ref_mat.release();
    tpl_mat.release();
    msk_mat.release();

    return qScriptValueFromSequence(engine(), matches);
}

QScriptValue ImagePrototype::findMaskedMatch(const QImage& tpl,
                                             const QImage& mask,
                                             double threshold) const {
    QImage image = THIS_IMAGE();
    MUST_BE_NOT_NULL(image, "image");
    MUST_BE_NOT_NULL(tpl, "tpl");
    MUST_BE_NOT_NULL(mask, "mask");
    MUST_BE_SMALLER(tpl, image, "tpl", "image");
    MUST_BE_SAME_SIZE(tpl, mask, "tpl", "mask");

    cv::Mat image_mat = Vision::qimageToBGRMat(withoutAlphaChannel(image));
    cv::Mat tpl_mat = Vision::qimageToBGRMat(withoutAlphaChannel(tpl));
    cv::Mat mask_mat = Vision::qimageToBGRMat(withoutAlphaChannel(mask));

    Match match =
        Vision::findMaskedMatch(image_mat, tpl_mat, mask_mat, threshold);

    image_mat.release();
    tpl_mat.release();
    mask_mat.release();

    return engine()->toScriptValue(match);
}

QScriptValue ImagePrototype::findMatches(const QImage& tpl, double threshold,
                                         int max_matches) const {
    QImage image = THIS_IMAGE();
    MUST_BE_NOT_NULL(image, "image");
    MUST_BE_NOT_NULL(tpl, "tpl");
    MUST_BE_SMALLER(tpl, image, "tpl", "image");

    cv::Mat image_mat = Vision::qimageToBGRMat(withoutAlphaChannel(image));
    cv::Mat tpl_mat = Vision::qimageToBGRMat(withoutAlphaChannel(tpl));

    // NOTE: Dont call findMaskedMatches here instead to save some checks, it
    // requires a non empty mask.
    QVector<Match> matches =
        Vision::findMatches(image_mat, tpl_mat, threshold, max_matches);

    image_mat.release();
    tpl_mat.release();

    return qScriptValueFromSequence(engine(), matches);
}

QScriptValue ImagePrototype::findMatch(const QImage& tpl,
                                       double threshold) const {
    QImage image = THIS_IMAGE();
    MUST_BE_NOT_NULL(image, "image");
    MUST_BE_NOT_NULL(tpl, "tpl");
    MUST_BE_SMALLER(tpl, image, "tpl", "image");

    cv::Mat image_mat = Vision::qimageToBGRMat(withoutAlphaChannel(image));
    cv::Mat tpl_mat = Vision::qimageToBGRMat(withoutAlphaChannel(tpl));

    // NOTE: Dont call findMaskedMatch here instead to save some checks, it
    // requires a non empty mask.
    Match match = Vision::findMatch(image_mat, tpl_mat, threshold);

    image_mat.release();
    tpl_mat.release();

    return engine()->toScriptValue(match);
}

QScriptValue ImagePrototype::findBlobs(const BlobTpl& blob_tpl,
                                       int min_distance,
                                       int min_repeatability) const {
    QImage image = THIS_IMAGE();
    MUST_BE_NOT_NULL(image, "image");

    BlobTpl tpl = blob_tpl;

    tpl.setMinBlobDistance(min_distance);
    tpl.setMinRepeatability(min_repeatability);

    cv::Mat image_mat = Vision::qimageToBGRMat(withoutAlphaChannel(image));
    QVector<Match> matches = Vision::findBlobs(image_mat, tpl.getBlobParams());

    image_mat.release();
    return qScriptValueFromSequence(engine(), matches);
}

QScriptValue ImagePrototype::markMatches(const QScriptValue& matches,
                                         const QColor& color,
                                         int thickness) const {
    QImage image = THIS_IMAGE();
    MUST_BE_ARRAY(matches, "matches");
    MUST_BE_NOT_NULL(image, "image");

    QVector<Match> native_matches;
    qScriptValueToSequence(matches, native_matches);

    QImage result =
        Vision::markMatches(image, native_matches, color, thickness);

    engine()->reportAdditionalMemoryCost(ImageSizeInBytes(result));
    return engine()->toScriptValue(result);
}

QScriptValue ImagePrototype::markMatch(const Match& match, const QColor& color,
                                       int thickness) const {
    QImage image = THIS_IMAGE();
    MUST_BE_NOT_NULL(image, "image");

    QImage result = Vision::markMatches(image, {match}, color, thickness);
    engine()->reportAdditionalMemoryCost(ImageSizeInBytes(result));
    return engine()->toScriptValue(result);
}

QString ImagePrototype::toString() const {
    QImage image = THIS_IMAGE();
    return QString("Image(width: %1, height: %2, bytes: %3)")
        .arg(image.width())
        .arg(image.height())
        .arg(ImageSizeInBytes(image));
}
