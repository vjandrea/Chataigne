/*
  ==============================================================================

	StreamDeckCommand.cpp
	Created: 23 Nov 2019 5:21:43pm
	Author:  bkupe

  ==============================================================================
*/

#include "Module/ModuleIncludes.h"

StreamDeckCommand::StreamDeckCommand(StreamDeckModule* _module, CommandContext context, var params, Multiplex* multiplex) :
	BaseCommand(_module, context, params, multiplex),
	streamDeckModule(_module),
	row(nullptr),
	column(nullptr),
	dial(nullptr),
	valueParam(nullptr)
{
	action = (StreamDeckAction)(int)params.getProperty("action", SET_COLOR);

	if (action == SET_COLOR || action == SET_IMAGE || action == SET_TEXT)
	{
		column = addIntParameter("Column", "The column of the button to set", 1, 1, STREAMDECK_MAX_COLUMNS);
		row = addIntParameter("Row", "The row of button to set", 1, 1, STREAMDECK_MAX_ROWS);
	}

	switch (action)
	{
	case SET_COLOR:
	case SET_ALL_COLOR:
		valueParam = addColorParameter("Color", "The color to set the button to", Colours::black);
		break;

	case SET_IMAGE:
	{
		StreamDeckModule::DeviceType t = streamDeckModule->deviceType->getValueDataAsEnum<StreamDeckModule::DeviceType>();
		int iconSize = t == StreamDeckModule::PLUS ? 120 : (t == StreamDeckModule::PLUS_XL ? 112 : (t == StreamDeckModule::XL ? 96 : 72));
		valueParam = addFileParameter("Image", "The image to set the button to. Square, " + String(iconSize) + "x" + String(iconSize) + "px recommended for this model (it will be stretched to fit otherwise).");
		((FileParameter*)valueParam)->fileTypeFilter = "*.png; *.jpg; *.jpeg";
		break;
	}

	case SET_TEXT:
		valueParam = addStringParameter("Text", "The text to set the button to", "");
		break;

	case SET_BRIGHTNESS:
		valueParam = addFloatParameter("Brightness", "The brightness to set to", .5f, 0, 1);
		break;

	case SET_DIAL_VALUE:
		dial = addIntParameter("Dial", "The dial to set, from left to right", 1, 1, STREAMDECK_MAX_DIALS);
		valueParam = addFloatParameter("Value", "The value to set the dial to, within the dial range set in the module's Dials settings.", 0);
		break;

	case SET_DIAL_SENSITIVITY:
		valueParam = addFloatParameter("Sensitivity", "How much each dial click changes a dial's Value. Applies to all dials.", .01f, 0, 1);
		break;
	default:
		break;
	}

	updateRanges();
	streamDeckModule->deviceType->addParameterListener(this);
	if (dial != nullptr)
	{
		streamDeckModule->dialRangeMin->addParameterListener(this);
		streamDeckModule->dialRangeMax->addParameterListener(this);
	}

	linkParamToMappingIndex(valueParam, 0);
}

StreamDeckCommand::~StreamDeckCommand()
{
	if (moduleRef.wasObjectDeleted()) return;
	streamDeckModule->deviceType->removeParameterListener(this);
	if (dial != nullptr)
	{
		streamDeckModule->dialRangeMin->removeParameterListener(this);
		streamDeckModule->dialRangeMax->removeParameterListener(this);
	}
}

// Row, Column and Dial go up to the module's Device type, but never below the value already set:
// plugging in a smaller deck must not move a command to another key.
void StreamDeckCommand::updateRanges()
{
	int rows, columns, dials;
	StreamDeckModule::getLayout(streamDeckModule->deviceType->getValueDataAsEnum<StreamDeckModule::DeviceType>(), rows, columns, dials);
	if (row != nullptr) row->setRange(1, jmax(rows, row->intValue()));
	if (column != nullptr) column->setRange(1, jmax(columns, column->intValue()));
	if (dial != nullptr) dial->setRange(1, jmax(dials, dial->intValue(), 1));

	// Set Dial Value's Value follows the dial range from the module's Dials settings.
	if (action == SET_DIAL_VALUE)
	{
		float rMin = streamDeckModule->dialRangeMin->floatValue(), rMax = streamDeckModule->dialRangeMax->floatValue();
		valueParam->setRange(jmin(rMin, rMax), jmax(rMin, rMax));
	}
}

void StreamDeckCommand::onExternalParameterValueChanged(Parameter* p)
{
	if (p == streamDeckModule->deviceType || p == streamDeckModule->dialRangeMin || p == streamDeckModule->dialRangeMax) updateRanges();
	BaseCommand::onExternalParameterValueChanged(p);
}

void StreamDeckCommand::loadJSONData(var data, bool createIfNotThere)
{
	// Open the ranges while loading, or a saved value above the device's size would be clamped.
	if (row != nullptr) row->setRange(1, STREAMDECK_MAX_ROWS);
	if (column != nullptr) column->setRange(1, STREAMDECK_MAX_COLUMNS);
	if (dial != nullptr) dial->setRange(1, STREAMDECK_MAX_DIALS);
	if (action == SET_DIAL_VALUE) valueParam->setRange(-100000, 100000);
	BaseCommand::loadJSONData(data, createIfNotThere);
	updateRanges();
}


void StreamDeckCommand::triggerInternal(int multiplexIndex)
{
	int r = row != nullptr ? jmax((int)getLinkedValue(row, multiplexIndex) - 1, 0) : 0;
	int c = column != nullptr ? jmax((int)getLinkedValue(column, multiplexIndex) - 1, 0) : 0;

	var val = getLinkedValue(valueParam, multiplexIndex);

	switch (action)
	{
	case SET_COLOR:
		if (val.size() >= 4) streamDeckModule->setColor(r, c, Colour::fromFloatRGBA(val[0], val[1], val[2], val[3]));
		break;

	case SET_IMAGE:
		streamDeckModule->setImage(r, c, val);
		break;

	case SET_ALL_COLOR:if (val.size() >= 4)
		if (val.size() >= 4) streamDeckModule->setAllColor(Colour::fromFloatRGBA(val[0], val[1], val[2], val[3]));
		break;

	case SET_BRIGHTNESS:
		streamDeckModule->brightness->setValue(val);
		break;

	case SET_TEXT:
		streamDeckModule->setText(r, c, val);
		break;

	case CLEAR_TEXTS:
		streamDeckModule->clearTexts();
		break;

	case SET_DIAL_VALUE:
	{
		int d = (int)getLinkedValue(dial, multiplexIndex) - 1;
		if (d >= 0 && d < streamDeckModule->dialValues.size()) streamDeckModule->dialValues[d]->setValue(val);
		break;
	}

	case SET_DIAL_SENSITIVITY:
		streamDeckModule->dialSensitivity->setValue(val);
		break;
	}
}
