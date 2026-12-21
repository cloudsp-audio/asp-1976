#include "LimiterArt.h"

#include "LimiterArtData.h"

#include <cmath>
#include <utility>

namespace analog::limiter {

namespace {

constexpr float plateCanvasWidth = 2000.0f;
constexpr float plateCanvasHeight = 552.0f;
// meter_plate.svg is drawn for the meter in the middle of the canvas; this panel has it here.
constexpr float meterFaceShiftX = 510.0f;
constexpr float meterFaceShiftY = 0.115623f;
constexpr double scaleEpsilon = 1.0e-4;

struct PartGeometry {
    float canvas;  // side of the part's square drawing, in its own pixels
    float designs; // side of the same square on the panel, in design pixels
};

PartGeometry geometryOf(LimiterArt::Part part) {
    if (part == LimiterArt::Part::Needle)
        return {780.0f, 190.0f};
    return {320.0f, static_cast<float>(LimiterArt::partSize)};
}

void useBestImageFiltering(juce::Drawable &drawable) {
    if (auto *image = dynamic_cast<juce::DrawableImage *>(&drawable))
        image->setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    if (auto *composite = dynamic_cast<juce::DrawableComposite *>(&drawable))
        for (int i = 0; i < composite->getNumChildren(); ++i)
            useBestImageFiltering(composite->getChild(i));
}

std::unique_ptr<juce::Drawable> parse(const char *data, int size) {
    auto drawable = juce::Drawable::createFromImageData(data, static_cast<std::size_t>(size));
    jassert(drawable != nullptr);
    useBestImageFiltering(*drawable);
    return drawable;
}

int pixelsFor(int designPixels, double physicalScale) {
    return static_cast<int>(std::ceil(designPixels * physicalScale - scaleEpsilon));
}

} // namespace

LimiterArt::LimiterArt()
    : meterFace_(parse(LimiterArtData::meter_plate_svg, LimiterArtData::meter_plate_svgSize)),
      backplate_(parse(LimiterArtData::backplate_svg, LimiterArtData::backplate_svgSize)) {
    const auto load = [this](Part part, const char *data, int size) {
        parts_[static_cast<std::size_t>(part)] = parse(data, size);
    };
    load(Part::KnobPrimary, LimiterArtData::knob_primary_svg, LimiterArtData::knob_primary_svgSize);
    load(Part::KnobSecondary, LimiterArtData::knob_secondary_svg,
         LimiterArtData::knob_secondary_svgSize);
    load(Part::ButtonPressed, LimiterArtData::button_pressed_svg,
         LimiterArtData::button_pressed_svgSize);
    load(Part::ButtonUnpressed, LimiterArtData::button_unpressed_svg,
         LimiterArtData::button_unpressed_svgSize);
    load(Part::Needle, LimiterArtData::meter_needle_svg, LimiterArtData::meter_needle_svgSize);
}

void LimiterArt::drawPart(juce::Graphics &graphics, Part part, juce::Point<float> centre,
                          float degrees) const {
    const auto [canvas, designs] = geometryOf(part);
    parts_[static_cast<std::size_t>(part)]->draw(
        graphics, 1.0f,
        juce::AffineTransform::translation(-canvas / 2, -canvas / 2)
            .scaled(designs / canvas)
            .rotated(juce::degreesToRadians(degrees))
            .translated(centre));
}

LimiterArt::Plate LimiterArt::acquirePlate(int pixelWidth, int pixelHeight) {
    auto found = plates_.find(pixelWidth);
    if (found == plates_.end()) {
        // The platform's native image type: Direct2D cannot draw a plain software image reliably.
        Plate plate{juce::Image(juce::Image::ARGB, pixelWidth, pixelHeight, true), {}};
        {
            juce::Graphics graphics(plate.image);
            const auto toPixels =
                juce::AffineTransform::scale(static_cast<float>(pixelWidth) / plateCanvasWidth,
                                             static_cast<float>(pixelHeight) / plateCanvasHeight);
            meterFace_->draw(
                graphics, 1.0f,
                juce::AffineTransform::translation(meterFaceShiftX, meterFaceShiftY)
                    .followedBy(toPixels));
            backplate_->draw(graphics, 1.0f, toPixels);
        }
        plate.edgeColour = plate.image.getPixelAt(pixelWidth / 2, 2);
        found = plates_.emplace(pixelWidth, CachedPlate{plate, 0}).first;
    }
    ++found->second.users;
    return found->second.plate;
}

void LimiterArt::releasePlate(int pixelWidth) {
    const auto found = plates_.find(pixelWidth);
    if (found != plates_.end() && --found->second.users == 0)
        plates_.erase(found);
}

PlateHolder::~PlateHolder() {
    if (width_ > 0)
        art_.releasePlate(width_);
}

void PlateHolder::useScale(double physicalScale) {
    // Rounded up, so the plate always covers the component; the rest is clipped.
    const int width = pixelsFor(LimiterArt::plateWidth, physicalScale);
    if (width == width_ || width <= 0)
        return;
    auto next = art_.acquirePlate(width, pixelsFor(LimiterArt::plateHeight, physicalScale));
    if (width_ > 0)
        art_.releasePlate(width_);
    plate_ = std::move(next);
    width_ = width;
}

} // namespace analog::limiter
