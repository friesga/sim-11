#ifndef _FAKEDATAPANELBUILDER_H_
#define _FAKEDATAPANELBUILDER_H_

#include "panel.h"

#include <vector>
#include <memory>

using std::vector;
using std::unique_ptr;

class FakeDataPanelBuilder : public PanelBuilder
{
public:
    // Functions required by the PanelBuilder interface
    Front* createFront (string imageFile, Front::EventHandler eventHandler) override;
    Front* createFront (string primaryImageFile,
        string secondaryImageFile,
        Front::State initialState,
        Front::EventHandler eventHandler) override;
    Indicator* createIndicator (string indicatorOffImage,
        string indicatorOnImage, Indicator::State showFigure) override;
    IndicatorButton* createIndicatorLatchingButton (Button::ImageNames const& imageNames,
        Button::TwoPositionsState initialState,
        Button::EventCallback buttonClicked, Indicator::State showIndicator) override;
    Button* createMultiPositionSwitch (vector<string> positionImages,
        Button::State initialState,
        Button::EventCallback switchClicked) override;
    unique_ptr<Panel> getPanel () override;

private:
    vector<unique_ptr<Front>> fronts_;
    vector<unique_ptr<Indicator>> indicators_;
    vector<unique_ptr<Button>> buttons_;
};

#endif // _FAKEDATAPANELBUILDER_H_
