/*
 * PrinterControlFeaturePlugin.h - Veyon feature plugin for locking printers on student computers
 *
 * Veyon-Add-on "Drucker sperren" (PrinterControl)
 * Copyright (c) 2026 Julian Rahn [mcjura03]
 *
 * Structure based on ScreenLockFeaturePlugin / PowerControlFeaturePlugin
 * from Veyon - https://veyon.io
 * Copyright (c) 2017-2026 Tobias Junghans <tobydox@veyon.io>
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

#include <atomic>
#include <memory>

#include <QElapsedTimer>
#include <QThreadPool>

#include "CommandLinePluginInterface.h"
#include "FeatureProviderInterface.h"
#include "KeepAnEyeOnItLicense.h"

class PrinterAccessBackend;

class PrinterControlFeaturePlugin : public QObject,
		CommandLinePluginInterface,
		FeatureProviderInterface,
		PluginInterface
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "io.veyon.Veyon.Plugins.PrinterControl")
	Q_INTERFACES(PluginInterface CommandLinePluginInterface FeatureProviderInterface)
public:
	explicit PrinterControlFeaturePlugin( QObject* parent = nullptr );
	~PrinterControlFeaturePlugin() override;

	// PluginInterface
	Plugin::Uid uid() const override
	{
		return Plugin::Uid{ QStringLiteral("50c062e7-80dd-4ab7-8fd4-6bf8e05d609b") };
	}

	QVersionNumber version() const override
	{
		return QVersionNumber( 1, 1 );
	}

	QString name() const override
	{
		return QStringLiteral("PrinterControl");
	}

	QString description() const override
	{
		return tr( "Drucker auf Schülercomputern sperren und freigeben" );
	}

	QString vendor() const override
	{
		return QStringLiteral("Julian Rahn [mcjura03]");
	}

	QString copyright() const override
	{
		return QStringLiteral("Julian Rahn");
	}

	// CommandLinePluginInterface
	QString commandLineModuleName() const override
	{
		return QStringLiteral("printercontrol");
	}

	QString commandLineModuleHelp() const override
	{
		return tr( "Drucken auf diesem Computer sperren, freigeben oder abfragen (erfordert Administrator-/root-Rechte)" );
	}

	QStringList commands() const override;
	QString commandHelp( const QString& command ) const override;

	// FeatureProviderInterface
	const FeatureList& featureList() const override
	{
		return m_features;
	}

	bool startFeature( VeyonMasterInterface& master, const Feature& feature,
					   const ComputerControlInterfaceList& computerControlInterfaces ) override;

	bool controlFeature( Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
						 const ComputerControlInterfaceList& computerControlInterfaces ) override;

	bool handleFeatureMessage( VeyonServerInterface& server,
							   const MessageContext& messageContext,
							   const FeatureMessage& message ) override;

	bool isFeatureActive( VeyonServerInterface& server, Feature::Uid featureUid ) const override;

public Q_SLOTS:
	CommandLinePluginInterface::RunResult handle_help( const QStringList& arguments );
	CommandLinePluginInterface::RunResult handle_lock( const QStringList& arguments );
	CommandLinePluginInterface::RunResult handle_unlock( const QStringList& arguments );
	CommandLinePluginInterface::RunResult handle_status( const QStringList& arguments );
	CommandLinePluginInterface::RunResult handle_license( const QStringList& arguments );

private:
	enum class Command
	{
		Lock,
		Unlock
	};

	PrinterAccessBackend& backend() const;
	bool isLockFeature( Feature::Uid featureUid ) const;

	/**
	 * Lizenz: Drucker auf höchstens so vielen Geräten gleichzeitig sperren, wie die Lizenz dieses
	 * Lehrer-PCs erlaubt (ohne Lizenz KeepAnEyeOnItLicense::FreeSeats). Schon gesperrte Geräte bleiben
	 * in der Liste, die übrigen kommen in Namensreihenfolge dazu. allComputers: alle Geräte des Masters,
	 * um gesperrte Geräte außerhalb der Auswahl mitzuzählen.
	 */
	ComputerControlInterfaceList licensedTargets( const ComputerControlInterfaceList& targets,
												  const ComputerControlInterfaceList& allComputers,
												  ComputerControlInterfaceList* refused );
	void setLockedAsync( bool locked );
	bool isLockedCached() const;

	// minimum time between two state queries of the backend
	static constexpr int StateCacheTimeoutMs = 1000;

	const Feature m_printerControlFeature;
	const Feature m_lockPrintersFeature;
	const Feature m_unlockPrintersFeature;
	const Feature m_printersLockedFeature;
	const FeatureList m_features;

	const QMap<QString, QString> m_commands;

	KeepAnEyeOnItLicense::Store m_license{ KeepAnEyeOnItLicense::printerControlProduct() };
	QElapsedTimer m_lastLicenseNotice;

	// created lazily since only Veyon Server and the CLI need it
	mutable std::unique_ptr<PrinterAccessBackend> m_backend;

	mutable QElapsedTimer m_stateCacheTimer;
	mutable bool m_lockedCache{false};
	mutable std::atomic<bool> m_stateCacheInvalid{true};

	// declared last: destroyed first, waiting for pending operations
	// before the backend goes away
	QThreadPool m_threadPool;

};
