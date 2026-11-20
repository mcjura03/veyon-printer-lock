/*
 * LinuxPrinterAccessBackend.cpp - locks printing on Linux by masking and stopping CUPS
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

#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

#include "LinuxPrinterAccessBackend.h"
#include "VeyonCore.h"

namespace {

constexpr int SystemctlTimeoutMs = 60 * 1000;

QString findSystemctl()
{
	// Veyon Server runs as root: only use systemctl from the standard system
	// directories and never search PATH, which might contain other directories
	return QStandardPaths::findExecutable( QStringLiteral("systemctl"),
										   { QStringLiteral("/usr/bin"), QStringLiteral("/bin"),
											 QStringLiteral("/usr/sbin"), QStringLiteral("/sbin") } );
}

}



LinuxPrinterAccessBackend::LinuxPrinterAccessBackend() :
	m_systemctl( findSystemctl() ),
	// order matters for stopping: first the activation triggers, then the daemon
	m_units( { QStringLiteral("cups.path"), QStringLiteral("cups.socket"), QStringLiteral("cups.service") } )
{
	if( m_systemctl.isEmpty() )
	{
		vWarning() << "PrinterControl: systemctl not found - printer locking will not work";
	}
}



bool LinuxPrinterAccessBackend::lockPrinters()
{
	if( m_systemctl.isEmpty() )
	{
		return false;
	}

	// mask first so that neither socket nor path activation can bring cupsd back
	if( runSystemctl( QStringList{ QStringLiteral("mask") } + m_units ) != 0 )
	{
		vWarning() << "PrinterControl: failed to mask CUPS units";
		return false;
	}

	for( const auto& unit : m_units )
	{
		// stopping a unit that does not exist on this distribution is not an error
		runSystemctl( { QStringLiteral("stop"), unit } );
	}

	const auto cupsStillRunning = isUnitActive( QStringLiteral("cups.service") );
	if( cupsStillRunning )
	{
		vWarning() << "PrinterControl: cups.service is still active after stopping it";
	}

	return cupsStillRunning == false && isLocked();
}



bool LinuxPrinterAccessBackend::unlockPrinters()
{
	if( m_systemctl.isEmpty() )
	{
		return false;
	}

	if( runSystemctl( QStringList{ QStringLiteral("unmask") } + m_units ) != 0 )
	{
		vWarning() << "PrinterControl: failed to unmask CUPS units";
		return false;
	}

	// start in reverse order: daemon first, then socket and path activation
	for( auto it = m_units.crbegin(); it != m_units.crend(); ++it )
	{
		runSystemctl( { QStringLiteral("start"), *it } );
	}

	return isLocked() == false;
}



bool LinuxPrinterAccessBackend::isLocked() const
{
	// Called very often, therefore no process is spawned here. A masked unit is
	// a symlink to /dev/null in /etc/systemd/system (persistent) or
	// /run/systemd/system (runtime mask by an administrator).
	for( const auto& dir : { QStringLiteral("/etc/systemd/system/"), QStringLiteral("/run/systemd/system/") } )
	{
		const QFileInfo unitFile( dir + QStringLiteral("cups.service") );
		if( unitFile.isSymLink() && unitFile.symLinkTarget() == QLatin1String("/dev/null") )
		{
			return true;
		}
	}

	return false;
}



int LinuxPrinterAccessBackend::runSystemctl( const QStringList& arguments, QString* output ) const
{
	QProcess process;
	process.setProcessChannelMode( QProcess::MergedChannels );
	process.start( m_systemctl, arguments );

	if( process.waitForFinished( SystemctlTimeoutMs ) == false )
	{
		vWarning() << "PrinterControl: systemctl" << arguments << "did not finish:" << process.errorString();
		process.kill();
		process.waitForFinished( 1000 );
		return -1;
	}

	const auto processOutput = QString::fromUtf8( process.readAll() ).trimmed();
	if( output )
	{
		*output = processOutput;
	}

	if( process.exitStatus() != QProcess::NormalExit )
	{
		return -1;
	}

	if( process.exitCode() != 0 )
	{
		vDebug() << "PrinterControl: systemctl" << arguments << "exited with" << process.exitCode() << processOutput;
	}

	return process.exitCode();
}



bool LinuxPrinterAccessBackend::isUnitActive( const QString& unit ) const
{
	return runSystemctl( { QStringLiteral("is-active"), QStringLiteral("--quiet"), unit } ) == 0;
}
