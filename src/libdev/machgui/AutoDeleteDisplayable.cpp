/*
 * A U T O D E L . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/AutoDeleteDisplayable.hpp"
#include "machgui/ui/PopupHost.hpp"

MachGuiAutoDeleteDisplayable::MachGuiAutoDeleteDisplayable(MachGui::PopupHost& host)
    : host_(host)
{
    host_.attach(*this);
}

MachGuiAutoDeleteDisplayable::~MachGuiAutoDeleteDisplayable()
{
    host_.detach(*this);
}

void MachGuiAutoDeleteDisplayable::closePopup()
{
    host_.close(*this);
}

void MachGuiAutoDeleteDisplayable::update()
{
}
