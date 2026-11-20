/*
 * LinuxPrinterAccessBackend.h - locks printing on Linux by masking and stopping CUPS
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

#include <QStringList>

#include "PrinterAccessBackend.h"

/*!
 * Locking: all CUPS systemd units (service, socket activation and path
 * activation) are masked and stopped. With cupsd gone and socket activation
 * disabled, neither applications nor lp/lpr can submit jobs. Masking (as
 * opposed to a runtime mask) keeps the lock in place across reboots.
 *
 * Unlocking: the units are unmasked and started again. Masking does not touch
 * the enabled/disabled state, so the original boot configuration is kept.
 *
 * Requires root privileges, which Veyon Server has on Linux.
 */
class LinuxPrinterAccessBackend : public PrinterAccessBackend
{
public:
	LinuxPrinterAccessBackend();

	QString name() const override
	{
		return QStringLiteral("linux-cups-systemd");
	}

	bool lockPrinters() override;
	bool unlockPrinters() override;
	bool isLocked() const override;

private:
	int runSystemctl( const QStringList& arguments, QString* output = nullptr ) const;
	bool isUnitActive( const QString& unit ) const;

	const QString m_systemctl;
	const QStringList m_units;

};
