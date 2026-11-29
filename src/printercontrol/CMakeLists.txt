# Veyon-Add-on "Drucker sperren" (PrinterControl)
# Copyright (c) 2026 Julian Rahn [mcjura03]
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Wird innerhalb des Veyon-Quellbaums gebaut: diesen Ordner nach veyon/plugins/printercontrol kopieren.

include(BuildVeyonPlugin)

set(printercontrol_SOURCES
	PrinterControlFeaturePlugin.cpp
	PrinterControlFeaturePlugin.h
	PrinterAccessBackend.cpp
	PrinterAccessBackend.h
	KeepAnEyeOnItLicense.cpp
	KeepAnEyeOnItLicense.h
	KeepAnEyeOnItLicenseKeys.h
	printercontrol.qrc
	)

if(VEYON_BUILD_WINDOWS)
	list(APPEND printercontrol_SOURCES
		WindowsPrinterAccessBackend.cpp
		WindowsPrinterAccessBackend.h)
elseif(VEYON_BUILD_LINUX)
	list(APPEND printercontrol_SOURCES
		LinuxPrinterAccessBackend.cpp
		LinuxPrinterAccessBackend.h)
endif()

build_veyon_plugin(printercontrol
	NAME PrinterControl
	DESCRIPTION "Veyon PrinterControl plugin"
	SOURCES ${printercontrol_SOURCES})

if(VEYON_BUILD_WINDOWS)
	target_link_libraries(printercontrol PRIVATE -ladvapi32 -liphlpapi)
endif()
