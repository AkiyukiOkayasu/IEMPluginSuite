TODO List
=========

* clear leftovers (channels)
  * forwarding of unused channels probably just classic REAPER behaviour (check different DAW!)
  * buffer.clear() on the 3rd and 4th channels hasno effect
  * could delete unused output if in/out channels would be 64, but this would
    probably confuse the user even more

* Plug-in crashes if automated parameter is changed manually

* Adjust output level / HRTF normlization consistent with static binaural decoder
  * Save normalization info in preset file

* Input order widget: only 1st order

* Reload list of available preset files after weights computation

* [FIXED: darker for better visibility] add colours to buttons

* [FIXED] optional: remove placeholders

* fix retriggering of preset loading when GUI reopens

* rethink accuracy slider range

* related to range: set default accuracy to a higher value (at least 5?)

* [FIXED] remove not needed files from Projucer file exporter

* parameter change blocks plug-in host: maybe add a thread for the parameter transition, showing a GUI to inform the user, MAYBE parallel processing (old parameters will be processed until new ones are ready)
  * Does not block host, but thread terminates if another plug-in is selected (undesired behaviour)


* GenWeights Thread:
  * [FIXED] replace 'busy' by more meaningful message for user in order to not scare him/her
  * [PARTLY FIXED] add cancel button
    * Current workarount: set the timeout of the ThreadWithProgressButton to a very long value (1 min.) to make sure it won't crash during, e.g., a time-consuming SHT.
    * TODO: Try to call threadShouldExit() periodically during pool::wait()
