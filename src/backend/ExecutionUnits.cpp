#include "backend/ExecutionUnits.h"

ExecutionUnits::ExecutionUnits(const ProcessorConfig &config)
	: units_{
		  {UnitType::ADDER, ExecutionUnit(config.adder)},
		  {UnitType::MULTIPLIER, ExecutionUnit(config.multiplier)},
		  {UnitType::DIVIDER, ExecutionUnit(config.divider)},
		  {UnitType::BRANCH, ExecutionUnit(config.branch)},
		  {UnitType::LOGIC, ExecutionUnit(config.logic)},
		  {UnitType::FP_ADDER, ExecutionUnit(config.fp_adder)},
		  {UnitType::FP_MULTIPLIER, ExecutionUnit(config.fp_multiplier)},
		  {UnitType::FP_DIVIDER, ExecutionUnit(config.fp_divider)},
	  } {}

void ExecutionUnits::receive(const Result &result) {
	for (auto &[type, unit] : units_) unit.receive(result);
}

void ExecutionUnits::flush() {
	for (auto &[type, unit] : units_) unit.flush();
}

void ExecutionUnits::squash(const std::vector<bool> &squashed) {
	for (auto &[type, unit] : units_) unit.squash(squashed);
}

void ExecutionUnits::dispatch() {
	for (auto &[type, unit] : units_) unit.dispatch();
}

void ExecutionUnits::advance() {
	for (auto &[type, unit] : units_) unit.advance();
}
