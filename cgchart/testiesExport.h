#pragma once
#include <QtCore/qglobal.h>
#ifdef TESTIES_BUILD_DLL
# define TESTIES_API Q_DECL_EXPORT
#else
# define TESTIES_API Q_DECL_IMPORT
#endif
