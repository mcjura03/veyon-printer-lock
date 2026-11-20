/*
 * PrinterAccessBackend.cpp - backend factory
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

#include "PrinterAccessBackend.h"
#include "VeyonCore.h"

#if defined(Q_OS_WIN)
#include "WindowsPrinterAccessBackend.h"
#elif defined(Q_OS_LINUX)
#include "LinuxPrinterAccessBackend.h"
#endif

namespace PrinterControl {

// Fallback for platforms without a real implementation: refuses every operation
class UnsupportedPrinterAccessBackend : public PrinterAccessBackend
{
public:
	QString name() const override
	{
		return QStringLiteral("unsupported");
	}

	bool lockPrinters() override
	{
		vWarning() << "PrinterControl: printer locking is not supported on this platform";
		return false;
	}

	bool unlockPrinters() override
	{
		return false;
	}

	bool isLocked() const override
	{
		return false;
	}
};

}



std::unique_ptr<PrinterAccessBackend> PrinterAccessBackend::create()
{
#if defined(Q_OS_WIN)
	return std::make_unique<WindowsPrinterAccessBackend>();
#elif defined(Q_OS_LINUX)
	return std::make_unique<LinuxPrinterAccessBackend>();
#else
	return std::make_unique<PrinterControl::UnsupportedPrinterAccessBackend>();
#endif
}
