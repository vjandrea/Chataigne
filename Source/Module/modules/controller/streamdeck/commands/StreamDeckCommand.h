/*
  ==============================================================================

    StreamDeckCommand.h
    Created: 23 Nov 2019 5:21:43pm
    Author:  bkupe

  ==============================================================================
*/

#pragma once

class StreamDeckCommand :
	public BaseCommand
{
public:
	enum StreamDeckAction { SET_COLOR, SET_IMAGE, SET_ALL_COLOR, SET_BRIGHTNESS, SET_TEXT, CLEAR_TEXTS, SET_DIAL_VALUE, SET_DIAL_SENSITIVITY };

	StreamDeckCommand(StreamDeckModule* _module, CommandContext context, var params, Multiplex* multiplex = nullptr);
	~StreamDeckCommand();

	StreamDeckAction action;
	StreamDeckModule* streamDeckModule;

	IntParameter* row;
	IntParameter* column;
	IntParameter* dial;
	Parameter * valueParam;

	void triggerInternal(int multiplexIndex) override;

	void updateRanges();
	void onExternalParameterValueChanged(Parameter* p) override;
	void loadJSONData(var data, bool createIfNotThere = false) override;

	static BaseCommand* create(ControllableContainer* module, CommandContext context, var params, Multiplex * multiplex) { return new StreamDeckCommand((StreamDeckModule*)module, context, params, multiplex); }


};