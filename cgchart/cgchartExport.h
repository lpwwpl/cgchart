#pragma once
#include <QtCore/qglobal.h>
#ifdef CGCHART_BUILD_DLL
# define CGCHART_API Q_DECL_EXPORT
#else
# define CGCHART_API Q_DECL_IMPORT
#endif
