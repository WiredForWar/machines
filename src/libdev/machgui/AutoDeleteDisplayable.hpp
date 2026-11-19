/*
 * A U T O D E L . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiAutoDeleteDisplayable

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_AUTODEL_HPP
#define _MACHGUI_AUTODEL_HPP

namespace MachGui
{
class PopupHost;
}

class MachGuiAutoDeleteDisplayable
// Canonical form revoked
{
public:
    explicit MachGuiAutoDeleteDisplayable(MachGui::PopupHost& host);

    virtual ~MachGuiAutoDeleteDisplayable();

    virtual bool containsMousePointer() = 0;

    virtual void update();

protected:
    void closePopup();

private:
    MachGuiAutoDeleteDisplayable(const MachGuiAutoDeleteDisplayable&) = delete;
    MachGuiAutoDeleteDisplayable& operator=(const MachGuiAutoDeleteDisplayable&) = delete;

    // Data members...
    MachGui::PopupHost& host_;
};

#endif

/* End AUTODEL.HPP **************************************************/
