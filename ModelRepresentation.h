#pragma once

#include <QObject>
#include "Model.h"

class ModelRepresentation : public QObject, public ModelObserver {
    Q_OBJECT

public:
    std::shared_ptr<Model> model;

    void update() override;

signals:
    void modelUpdated();
};
