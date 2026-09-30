#pragma once

#include "core/Controller.h"

#include <QObject>

class QObjectAdapter : public QObject, public Controller::Observer {
    Q_OBJECT

public:
    void update(Controller &controller) override {
        emit modelUpdated();
    }

signals:
    void modelUpdated();
};
