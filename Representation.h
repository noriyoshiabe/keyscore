#pragma once

#include <QObject>
#include "ApplicationModel.h"

class Representation : public QObject, public Observer {
    Q_OBJECT

public:
    std::shared_ptr<ApplicationModel> appModel;

    void update() override;

signals:
    void modelUpdated();
};
