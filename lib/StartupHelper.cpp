#include "StartupHelper.h"

#include "PlatformUtils.h"

#include <QtConcurrentRun>

void StartupHelper::runInitFunc()
{
	m_initFunc();
	emit startupComplete();
}

void StartupHelper::doWait()
{
}

void StartupHelper::watchForStartup()
{
	QThreadPool::globalInstance()->start([this]{
		while (QCoreApplication::startingUp())
		{
			PlatformUtils::msleep(100);
		}
		QMetaObject::invokeMethod(this, "runInitFunc", Qt::QueuedConnection);

	});
}

