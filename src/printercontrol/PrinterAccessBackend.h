/*
 * PrinterAccessBackend.h - platform independent interface for locking printers
 *
 * Veyon-Add-on "Drucker sperren" (PrinterControl)
 * Copyright (c) 2026 Julian Rahn [mcjura03]
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <memory>

#include <QString>

/*!
 * A backend locks or unlocks all printing on the local computer.
 *
 * Every method may block for several seconds (stopping/starting system
 * services), so the plugin never calls lock() or unlock() from the server's
 * main thread. isLocked() has to be cheap since the server queries it
 * frequently to report the feature state to Veyon Master.
 *
 * The lock is applied at system level and therefore survives a reboot of
 * the student computer until it is explicitly lifted again.
 */
class PrinterAccessBackend
{
public:
	virtual ~PrinterAccessBackend() = default;

	//! Short technical name used in log messages and CLI output
	virtual QString name() const = 0;

	//! Prevent any new print jobs on this computer
	virtual bool lockPrinters() = 0;

	//! Allow printing again
	virtual bool unlockPrinters() = 0;

	//! Whether printing is currently locked
	virtual bool isLocked() const = 0;

	//! Creates the backend matching the platform this plugin was built for
	static std::unique_ptr<PrinterAccessBackend> create();
};
