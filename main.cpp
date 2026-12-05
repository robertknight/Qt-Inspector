
#include "ExternalWidgetPicker.h"
#include "GdbLibraryInjector.h"
#include "PreloadInjector.h"
#include "TargetApplicationProxy.h"
#include "WidgetInspector.h"

#include "lib/InspectorServer.h"
#include "lib/ObjectProxy.h"
#include "lib/PlatformUtils.h"
#include "lib/StartupHelper.h"

#include <QApplication>
#include <QtCore/QLibrary>
#include <QtCore/QMargins>
#include <QtCore/QProcess>

#include <QtDebug>
#include <QThreadPool>

QString injectorLibPath()
{
#if defined(Q_OS_LINUX) || defined(Q_OS_MACOS)
	// get path of shared library containing the qtInspectorInit entry
	// point. See notes about this in CMakeLists.txt
	return PlatformUtils::binaryPath(reinterpret_cast<void*>(&qtInspectorInit));
#else
	return "lib/QtInspector.dll";
#endif
}

int main(int argc, char** argv)
{
	QApplication app(argc,argv);

	qRegisterMetaType<QMargins>();

	QStringList args = app.arguments();
	if (args.size() < 2)
	{
		qWarning() << "Usage: qtinspector <pid>|<program> (<args>...)";
		StartupHelper::release();
		return 2;
	}

	QProcess process;
	int targetPid = args.at(1).toInt();

	// inject the helper library
	QScopedPointer<Injector> injector;
	if (targetPid != 0)
	{
#ifdef Q_OS_UNIX
		injector.reset(new GdbLibraryInjector);
#endif
		if (!injector->inject(targetPid, injectorLibPath(), "qtInspectorInit"))
		{
			return 1;
		}
	}
	else
	{
#ifdef Q_OS_UNIX
		injector.reset(new PreloadInjector);
#endif
		QStringList programArgs;
		for (int i=2; i < args.size(); i++)
		{
			programArgs << args.at(i);
		}
		if (!injector->startAndInject(args.at(1),programArgs,injectorLibPath(),"qtInspectorInit",&targetPid))
		{
			return 1;
		}
	}

	TargetApplicationProxy proxy;
	if (!proxy.connectToTarget(targetPid))
	{
		qWarning() << "Failed to inject helper library into process <pid>";
	}

	WidgetPicker* picker = new ExternalWidgetPicker(&proxy,0);

	WidgetInspector inspector(&proxy);
	inspector.setWidgetPicker(picker);
	inspector.show();

	int result = app.exec();

	if (process.state() == QProcess::Running && !process.waitForFinished())
	{
		qWarning() << "Failed to wait for process" << process.processId() << "to exit";
	}

	return result;
}

