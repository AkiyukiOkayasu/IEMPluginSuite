TODO List
=========

* reset to max. available expansion if exceeded on accuracy slider order does not work anymore

* weights generation is aborted if selecting another plugin

* Crash probably due to high memory usage was reported, could not be reproduced yet

* Plug-in crashes if automated parameter is changed manually

* Find cause for occasional assertion in juce_LookAndFeel.cpp:72
  * [WIP] call setLookAndFeel at beginning of constructor might solve problem - test!

* Adjust output level / HRTF normlization consistent with static binaural decoder
  * Save normalization info in preset file

* GenWeights: Better use eigenvalue decomposition instead of SVD for computation of K

* getSampleRate() only valid in processBlock!

* Remove unnecessary debug output

* Output file directory chooser

* add colours to buttons or move "select folder" button to drop down menu
  and colorize only one button

* parameter change blocks plug-in host: maybe add a thread for the parameter transition, showing a GUI to inform the user, MAYBE parallel processing (old parameters will be processed until new ones are ready)

* GenWeights Thread:
  * [FIXED] replace 'busy' by more meaningful message for user in order to not scare him/her
  * [FIXED] add cancel button
    * Current workaround: set the timeout of the ThreadWithProgressButton to a very long value (1 min.) to make sure it won't crash during, e.g., a time-consuming SHT.
    * TODO: Try to call threadShouldExit() periodically during pool::wait()
  * Does not block host, but thread terminates if another plug-in is selected (undesired behaviour)

* Add more metadata to preset file (e.g. date generated)


Fixed
-----

* [FIXED] error messages displayed in reaper must be checked

* [FIXED] HDF5 does not overwrite files
  * possible fix: delete file in advance (test on windows!)

* [FIXED] BUG: Order is not restored anymore after opening project!

* [FIXED] fix retriggering of preset loading when GUI reopens

* [FIXED] Input order widget: only 1st order

* [FIXED] optional: remove placeholders

* [FIXED] remove not needed files from Projucer file exporter

* [Fixed] rethink accuracy slider range
    * [Fixed - set to 3]related to range: set default accuracy to a higher value (at least 5?)
    * [Fixed] set a higher default value, e.g., 12.

* [FIXED] disappearing filename if only one file in directory

* [FIXED] Maybe remove Preset during weights computation and load new file afterwards

* [FIXED] Reload list of available preset files after weights computation or folder select

* [FIXED] clear leftovers (channels)
  * forwarding of unused channels probably just classic REAPER behaviour (check different DAW!)
  * buffer.clear() on the 3rd and 4th channels hasno effect
  * could delete unused output if in/out channels would be 64, but this would
    probably confuse the user even more

