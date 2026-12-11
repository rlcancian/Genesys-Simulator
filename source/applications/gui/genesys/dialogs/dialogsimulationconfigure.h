#ifndef DIALOGSIMULATIONCONFIGURE_H
#define DIALOGSIMULATIONCONFIGURE_H

#include "../../../../kernel/simulator/model/ModelSimulation.h"
#include "kernel/util/Util.h"
#include <QDialog>
#include <string>

class QComboBox;
namespace GenesysKernel {
class ExperimentManager;
class SimulationReporter_if;
}
using GenesysKernel::ExperimentManager;
using GenesysKernel::SimulationReporter_if;

namespace Ui {
	class DialogSimulationConfigure;
}

class DialogSimulationConfigure : public QDialog
{
	Q_OBJECT

public:
	explicit DialogSimulationConfigure(QWidget *parent = nullptr);
	~DialogSimulationConfigure();
	void setModelSimulation(ModelSimulation* modelSimulation);
	void setExperimentManager(ExperimentManager* experimentManager);
	void setParallelizationSettings(bool* enabled, int* localThreads, int* batchSize);

public slots:
	void accept() override;
	void reject() override;

private:
	struct SimulationConfiguration {
		unsigned int numberOfReplications = 1;
		GenesysKernel::Util::TimeUnit replicationBaseTimeUnit = GenesysKernel::Util::TimeUnit::unknown;
		double replicationLength = 0.0;
		GenesysKernel::Util::TimeUnit replicationLengthTimeUnit = GenesysKernel::Util::TimeUnit::unknown;
		double warmUpPeriod = 0.0;
		GenesysKernel::Util::TimeUnit warmUpPeriodTimeUnit = GenesysKernel::Util::TimeUnit::unknown;
		std::string terminatingCondition;
		bool initializeSystem = true;
		bool initializeStatistics = true;
		bool stepByStep = false;
		bool pauseOnEvent = false;
		bool pauseOnReplication = false;
		bool parallelizationEnabled = false;
		int parallelizationThreads = 1;
		int parallelizationBatchSize = 100;
		bool distributedParallelizationEnabled = false;
		std::string distributedCoordinatorUrl;
		std::string distributedToken;
	};

	void _populateTimeUnitComboBoxes();
	void _loadModelSimulation();
	void _loadSimulationReporter();
	void _loadExperimentManager();
	void _loadParallelizationSettings();
	SimulationConfiguration _configurationFromUi() const;
	bool _hasPendingChanges() const;
	GenesysKernel::Util::TimeUnit _timeUnitFromComboBox(const QComboBox* comboBox) const;
	void _setTimeUnitComboBoxIndex(QComboBox* comboBox, GenesysKernel::Util::TimeUnit timeUnit);
	void _applyIfChanged(const SimulationConfiguration& edited);

	Ui::DialogSimulationConfigure *ui;
	ModelSimulation* _modelSimulation = nullptr;
	SimulationReporter_if* _simulationReporter = nullptr;
	ExperimentManager* _experimentManager = nullptr;
	bool* _parallelizationEnabled = nullptr;
	int* _parallelizationThreads = nullptr;
	int* _parallelizationBatchSize = nullptr;
	SimulationConfiguration _originalConfiguration;
};

#endif // DIALOGSIMULATIONCONFIGURE_H
