// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      control_module.h
//      Purpose :   Control of the Vectrex from the PC, over the serial link, interface.
//      Date :      11th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include "common_module.h"

void CTLUpdate(void);                                                               // Do any commands that have come.
void CTLSetWaiting(bool on);                                                         // There is no machine yet, as its ROM is missing
bool CTLHasNewCartridge(void);                                                      // CART came, since the last time this was asked
