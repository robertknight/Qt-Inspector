#include "StartupHelper.h"

#include "PlatformUtils.h"

#include <QtConcurrentRun>
#include <qcoreapplication.h>

QAtomicInt StartupHelper::m_released = 0;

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
	QThreadPool::globalInstance()->start([this] {
		while (QCoreApplication::startingUp() && !m_released.loadRelaxed()) {
			PlatformUtils::msleep(100);
		}
		QMetaObject::invokeMethod(this, "runInitFunc", Qt::QueuedConnection);
	});
}

void StartupHelper::release()
{
	m_released.storeRelaxed(1);
}
