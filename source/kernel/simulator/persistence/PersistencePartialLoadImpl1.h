#ifndef MODELPERSISTENCEPARTIALLOADIMPL1_H
#define MODELPERSISTENCEPARTIALLOADIMPL1_H

#include "PersistenceDefaultImpl2.h"
#include "../model/Model.h"

namespace GenesysKernel {

class PersistencePartialLoadImpl1 : public PersistenceDefaultImpl2 {
public:
	explicit PersistencePartialLoadImpl1(Model* model);

public:
	bool load(std::string filename) override;

private:
	Model* _model;
};

} // namespace GenesysKernel

// TEMPORARY NAMESPACE-MIGRATION BRIDGE: remove after all consumers use
// GenesysKernel::PersistencePartialLoadImpl1 explicitly.
using GenesysKernel::PersistencePartialLoadImpl1;

#endif /* MODELPERSISTENCEPARTIALLOADIMPL1_H */
