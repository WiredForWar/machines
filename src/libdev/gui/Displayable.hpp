/*
 * D I S P L A Y A B L E . H P P
 * (c) Charybdis Limited, 1997. All Rights Reserved.
 */

// Note on GuiDisplayables::absoluteBoundary()...
//
//  +-+
//  | | = one pixel
//  +-+
//
//  A = Coord(0,0)   minCorner
//  B = Coord(4,4)   maxCorner
//
//          +-+-+-+-+-+
//          |A|#|#|#| |
//          +-+-+-+-+-+
//          |#|#|#|#| |
//          +-+-+-+-+-+
//          |#|#|#|#| |
//          +-+-+-+-+-+
//          | | | | |B|
//          +-+-+-+-+-+
//
// The GuiDisplayable depicted above is 4 pixels wide and 4 pixels high. As you can
// see on the diagram the absoluteBoundary().maxCorner() is positioned at (4,4). Note
// that you should not render anything in the last column or row ( as depicted above ).
// This enables you to, for whatever reason, set up a GuiDisplayable that is of zero width
// and zero height. The coords for this GuiDiplayable would be minCorner (0,0) and
// maxCorner (0,0). It would not be correct to render anything in the screen pixel (0,0).
// Note also that mouse hit detection does not occur in the last column and last row.
//
// When constructing a GuiDisplayable the easiest way to remember what coords to set it
// up with is by using width and height info, for example :
//
// GuiDisplayable( parent, Gui::Boundary( topLeftPixel.x(), topLeftPixel.y(), topLeftPixel.x() + width, topLeftPixel.y()
// + height ) );
//

#ifndef _GUI_DISPLAYA_HPP
#define _GUI_DISPLAYA_HPP

#include "ctl/Vector.hpp"
#include "device/ButtonEvent.hpp"
#include "gui/gui.hpp"

class GuiKeyEvent;
class GuiMouseEvent;
class GuiEvent;
// class DevButtonEvent;

using GuiCharEvent = DevButtonEvent;

// GuiDisplayable is the root of the class heirarchy of screen objects.
// It defines framework protocols for display and responding to
// user input events.

class GuiDisplayable
// cannonical form revoked
{
public:
    // Children are displayed back to front: one in a later layer is drawn over
    // one in an earlier layer, and is offered the mouse before it.
    enum Layer
    {
        LAYER1,
        LAYER2,
        LAYER3,
        LAYER4,
        LAYER5,
    };

    static constexpr Layer AllLayers[] = {
        LAYER1,
        LAYER2,
        LAYER3,
        LAYER4,
        LAYER5,
    };

    static constexpr std::size_t NUM_LAYERS = std::size(AllLayers);

    // since subclasses of GuiDisplayable are owned by their parent
    // GuiDisplayable, they should _only_ be allocated on the heap.
    explicit GuiDisplayable(GuiDisplayable* pParent, Layer layer = LAYER1);

    GuiDisplayable(GuiDisplayable* pParent, const Gui::Boundary& relativeBoundary, Layer layer = LAYER1);
    // PRE( pParent != NULL );
    // PRE( pParent->boundary().contains( boundary() ) );
    // POST( not isRoot() );
    // POST( pParent->hasChild( this ) );
    // POST ( useFastSecondDisplay() );

    // Render the gui displayable if it is visible and has changed. Should be called on GuiRoot only
    // as the function is recursive.
    void display();

    // True if top level gui displayable
    bool isRoot() const;

    // Get the immediate parent gui displayable
    const GuiDisplayable* parent() const;

    bool isEnabled() const;
    void setEnabled(bool enabled);

    // true iff the component has not been marked invisible
    // by some entity _and_ it deems itself eligible for
    // visualisation and user interaction
    bool isVisible() const;
    // POST( implies( result, isEligableForVisibility() );

    // true iff the component deems itself
    // eligible for visualisation and user interaction,
    // default implementation returns true
    virtual bool isEligableForVisibility() const;

    void setVisible(bool visible);
    // POST( iff( visible and isEligableForVisibility(), isVisible() ) );

    // Returns true is GuiKeyEvent was "used" by this GuiDisplayable
    virtual bool doHandleKeyEvent(const GuiKeyEvent&);

    // Returns true is DevButtonEvent was "used" by this GuiDisplayable
    virtual bool doHandleCharEvent(const GuiCharEvent&);

    virtual void doHandleMouseClickEvent(const GuiMouseEvent& rel);
    virtual void doHandleMouseEnterEvent(const GuiMouseEvent& rel);
    virtual void doHandleMouseExitEvent(const GuiMouseEvent& rel);
    virtual void doHandleMouseScrollEvent(GuiMouseEvent* event);
    virtual void doHandleContainsMouseEvent(const GuiMouseEvent& rel);

    unsigned width() const;
    unsigned height() const;
    Gui::Size size() const;

    Gui::Coord relativeCoord() const;
    Gui::Coord absoluteCoord() const;
    Gui::Coord relativeCoord(const GuiDisplayable& ancestor) const;
    const Gui::Boundary &relativeBoundary() const;
    Gui::Boundary relativeBoundary(const GuiDisplayable& ancestor) const;

    const Gui::Boundary& absoluteBoundary() const;

    // Place this displayable, taking its children along. Calls doResized() if
    // the size changed.
    void setRelativeBoundary(const Gui::Boundary& boundary);

    // The size this displayable would like, and the smallest it can be shown at
    // and still make sense. A displayable that can measure its own content says
    // so here; one that cannot asks for the size it already has, which is what
    // whoever built it chose.
    virtual Gui::Size sizeHint() const;
    virtual Gui::Size minimumSizeHint() const;

    // How far below the top of this displayable the text in it sits, for a given
    // height of it, or -1 for one with no text to line up. A row of a layout takes
    // the largest of these and gives every displayable in it the same one, so that
    // what is written across the row reads as one line whatever it is set in.
    virtual int baselineAt(MATHEX_SCALAR height) const;

    bool contains(Gui::XCoord x, Gui::YCoord y) const;
    // POST( iff( result, boundary().contains( Gui::Coord( x, y ) ) ) );

    virtual bool contains(const Gui::Coord& c) const;
    // POST( iff( result, boundary().contains( c ) ) );

    static Gui::Box translateBox(const Gui::Box&, const Gui::Coord& c);
    // translate b by c

    void addChild(GuiDisplayable* pNewChild, Layer);
    // PRE( not hasChild( pNewChild ) );
    // POST( hasChild( pNewChild ) );

    // delete pChild, removing it from the list of children
    void deleteChild(GuiDisplayable* pChild);
    // PRE( hasChild( pNewChild ) );
    // POST( not hasChild( pChild ) );

    void deleteAllChildren();

    // Move pChild from its current parent (if any) into this displayable at the given layer.
    // No-op if pChild is already a child of this.
    void reparentChild(GuiDisplayable* pChild, Layer layer);

    // Remove this displayable from its parent's child list and clear its parent pointer.
    // No-op if this has no parent.
    void detachFromParent();

    bool hasChild(const GuiDisplayable*) const;
    bool recursivelyHasChild(const GuiDisplayable*) const;

    using Children = ctl_vector<GuiDisplayable*>;

    GuiDisplayable* parent();

    GuiDisplayable* findRoot(GuiDisplayable* current);

    // call this method when a subclass undergoes a state
    // change which alters the display of the object
    void changed();
    bool hasChanged() const;

    // As changed(), for this displayable and everything under it. A change that
    // alters what every widget draws -- the images behind them being read again
    // -- belongs to no one of them, and marking only the root leaves the rest
    // showing what they last drew.
    void changedIncludingChildren();

    // Indicates that display should be called every frame for this gui displayable
    bool redrawEveryFrame() const;
    void redrawEveryFrame(bool);

    // Does this gui displayable have any children.
    bool empty() const;

    // Iterate through children until most derived child containing coord is found.
    GuiDisplayable* innermostContaining(const Gui::Coord& c);
    GuiDisplayable* innermostContainingCheckProcessesMouseEvents(const Gui::Coord& c);

    // Change the layer that the gui displayable is in.
    void setLayer(Layer);
    // PRE( hasParent() );

    // True if fast second display turned on. This causes the second call to doDisplay ( for the double buffering )
    // to be by-passed, instead the area covered by this GuiDisplayable is copied from the front buffer to the
    // back buffer.
    bool useFastSecondDisplay() const;
    void useFastSecondDisplay(bool);

    // Does this GuiDisplayable want to receive mouse enter, exit and contains messages
    virtual bool processesMouseEvents() const;

    ///////////////////////////////
    // Keyboard focus.
    //
    // A displayable joins the focus chain by accepting the focus, and is offered
    // the keys in the order the members of that chain accepted it. Exactly one of
    // them holds the focus at a time.

    enum class NavKey
    {
        TAB_FOWARD,
        TAB_BACKWARD,
        UP_ARROW,
        DOWN_ARROW,
        LEFT_ARROW,
        RIGHT_ARROW,
    };

    bool acceptsFocus() const;
    void setAcceptsFocus(bool);

    // False while something in front of this displayable is taking the keys, or
    // while what it holds gives it nothing to do with them. Being disabled is not
    // asked about here: GuiManager::canTakeFocus() covers that for everyone.
    virtual bool isFocusEnabled() const;

    // True when this is the displayable the keys are going to.
    bool isFocusControl() const;

    bool hasFocusSet() const;
    virtual void hasFocus(bool);

    // Enter activates the displayable holding the focus. Answer true to consume it.
    virtual bool executeControl();
    // PRE( isFocusControl() );
    // PRE( isFocusEnabled() );

    // Answer a navigation key by naming the displayable to move to. Answer false
    // to be moved along the chain instead.
    virtual bool doHandleNavigationKey(NavKey, GuiDisplayable** ppNavFocus);

    // Override where the arrow and tab keys lead. Unset, they follow the chain.
    void setTabFowardNavControl(GuiDisplayable*);
    void setTabBackwardDownNavControl(GuiDisplayable*);
    void setLeftNavControl(GuiDisplayable*);
    void setRightNavControl(GuiDisplayable*);
    void setUpNavControl(GuiDisplayable*);
    void setDownNavControl(GuiDisplayable*);

    // Withhold the focus for as long as something in front is taking the keys.
    void suppressFocus(bool);

    // The displayable Escape reaches, whichever one holds the focus.
    void escapeControl(bool);
    bool isEscapeControl() const;

    // The displayable Enter falls back to when the one holding the focus
    // does not consume it.
    void defaultControl(bool);
    bool isDefaultControl() const;

#ifndef _PRODUCTION_RELEASE
    virtual const char* description() const;
#endif

    // Fixes problem with screen going white when resolution is changed on certain cards
    static bool& useFourTimesRender();

    void absoluteCoord(const Gui::Coord& absCoord);

protected:
    // PRE( implies( not isRoot(), parent().contains( Gui::Box( absCoord, width(), height() ) ) );
    // POST( absoluteCoord() == absCoord );
    // POST( boundary() == Gui::Box( absCoord, width(), height() ) ) );

    void relativeCoord(const Gui::Coord& c);
    // PRE_DATA( GuiVec diff = relativeCoord() - c );
    // PRE( implies( not isRoot(), parent().contains( translateBox( boundary(), diff ) ) ) );
    // POST( relativeCoord() == c );
    // POST( boundary() == translateBox( old( boundary() ), diff ) );

    void positionChildAbsolute(GuiDisplayable* pChild, const Gui::Coord& absCoord);
    // PRE( hasChild( pChild ) );
    // POST( pChild->absoluteCoord() == c );

    void positionChildRelative(GuiDisplayable* pChild, const Gui::Coord& relCoord);
    // PRE( hasChild( pChild ) );
    // POST( pChild->relativeCoord() == c );

    // Function that actually does the rendering
    virtual void doDisplay() = 0;

    // Called once the new size is in place, for a displayable that arranges its
    // own children. The default does nothing, leaving them where they were put.
    virtual void doResized();

    // Called once the new state is in place, for a displayable holding something
    // that only makes sense while it is enabled. A redraw is already asked for.
    virtual void doEnabledChanged();

    virtual ~GuiDisplayable();

    Children& children(Layer);
    const Children& children(Layer) const;
    Children& children();
    const Children& children() const;

    // POST( translate( result ) == boundary() );

    Gui::Coord translate(Gui::XCoord x, Gui::YCoord) const;
    Gui::Coord translate(const Gui::Coord&) const;
    Gui::Box translate(const Gui::Box&) const;

    void fill(const Gui::Colour& colour);

    void filledRectangle(const Gui::Box& rel, const Gui::Colour& colour);
    // PRE( boundary().contains( translate( rel ) ) );

    void hollowRectangle(const Gui::Box& rel, const Gui::Colour& colour, unsigned thickness);
    // PRE( boundary().contains( translate( rel ) ) );

    ///////////////////////////////

    void line(const Gui::Coord& rel1, const Gui::Coord& rel2, const Gui::Colour&, unsigned thickness);
    // PRE( boundary().contains( translate( rel1 ) ) );
    // PRE( boundary().contains( translate( rel2 ) ) );

    void horizontalLine(const Gui::Coord& rel1, unsigned length, const Gui::Colour&, unsigned thickness);
    // PRE( boundary().contains( translate( rel1 ) ) );
    // PRE( boundary().contains( translate( rel1.x() + length, rel1.y() ) ) );

    void verticalLine(const Gui::Coord& rel1, unsigned height, const Gui::Colour&, unsigned thickness);
    // PRE( boundary().contains( translate( rel1 ) ) );
    // PRE( boundary().contains( translate( rel1.x(), rel1.y() + height ) ) );

    ///////////////////////////////

    void bevel(const Gui::Box& rel, unsigned thickness, const Gui::Colour& hiCol, const Gui::Colour& loCol);
    // PRE( boundary().contains( translate( rel ) ) );

    void removeChild(GuiDisplayable* pChild);
    // PRE( hasChild( pChild ) );

    virtual void doRemoveChild(GuiDisplayable* pChild);
    // PRE( hasChild( pChild ) );

private:
    GuiDisplayable(const GuiDisplayable&) = delete;
    bool operator==(const GuiDisplayable&) const = delete;
    GuiDisplayable& operator=(const GuiDisplayable&) = delete;

    void changed(bool);

    void normalDisplay();
    void fastDisplay();
    void fastDisplayChildren();
    bool firstDisplay() const;
    bool secondDisplay() const;

    // private ctor for GuiRoot
    friend class GuiRoot;
    GuiDisplayable(const Gui::Boundary&);

    // Data members
    GuiDisplayable* pParent_{};
    Gui::Box relativeBox_;
    Gui::Box absoluteBox_;
    bool enabled_ = true;
    bool isVisible_ = true;
    int changed_{};
    bool redrawEveryFrame_{};
    Children children_[NUM_LAYERS];
    Children allChildren_;
    bool useFastSecondDisplay_ = true;

    bool acceptsFocus_{};
    bool hasFocus_{};
    bool focusSuppressed_{};
    bool escapeControl_{};
    bool defaultControl_{};

    GuiDisplayable* pTabFowardNavControl_{};
    GuiDisplayable* pTabBackwardNavControl_{};
    GuiDisplayable* pLeftNavControl_{};
    GuiDisplayable* pRightNavControl_{};
    GuiDisplayable* pUpNavControl_{};
    GuiDisplayable* pDownNavControl_{};
};

//////////////////////////////////////////////////////////////////////

#endif // #ifndef _GUI_DISPLAYA_HPP
