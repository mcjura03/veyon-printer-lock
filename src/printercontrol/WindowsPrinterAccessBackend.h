/*
 * WindowsPrinterAccessBackend.h - locks printing on Windows by disabling the print spooler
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

#include "PrinterAccessBackend.h"

/*!
 * Locking: the start type of the "Spooler" service (Druckwarteschlange) is set
 * to "disabled" and the service, including services depending on it (e.g. Fax),
 * is stopped. Without the spooler no application can submit print jobs - this
 * covers local, network and virtual printers (e.g. "Microsoft Print to PDF").
 * Because the start type stays "disabled", the lock survives a reboot.
 *
 * Unlocking: the start type is set back to "automatic" (the Windows default)
 * and the service is started.
 *
 * Requires administrative privileges; Veyon Server runs as SYSTEM.
 */
class WindowsPrinterAccessBackend : public PrinterAccessBackend
{
public:
	QString name() const override
	{
		return QStringLiteral("windows-spooler");
	}

	bool lockPrinters() override;
	bool unlockPrinters() override;
	bool isLocked() const override;

};
