#ifndef EffectorPool_h
#define EffectorPool_h

#include "AbstractEffector.h"
#include "CircularArray.h"
#include "../BottangoArduinoConfig.h"

class EffectorPool
{

public:
    EffectorPool();

    void addEffector(AbstractEffector *effector);

    void removeEffector(char *identifier);

    void addCurveToEffector(char *identifier, Curve *curve);

    void updateEffectorSignalBounds(char *identifier, int minSignal, int maxSignal, int signalSpeed);

    void syncEffector(char *identifier, int syncValue);

    void autoSyncEffector(char *identifer, int direction);

    void homeEffector(char *identifier);

    void resetHomeEffector(char *identifier);

    void clearCurvesForEffector(char *identifier);

    void updateAllDriveTargets();

    unsigned long getUpdateGeneration() const;

    void deregisterAll();

    void clearAllCurves();

    bool effectorUsesFloatCurve(char *identifier);

    AbstractEffector *getEffector(char *identifier);

private:
    CircularArray<AbstractEffector> effectors = CircularArray<AbstractEffector>(MAX_REGISTERED_EFFECTORS);
    unsigned long updateGeneration = 0;
};

#endif // BOTTANGOARDUINO_SERVOPOOL_H
