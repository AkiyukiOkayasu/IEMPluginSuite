TODO List
=========

* clear leftovers (channels)

* Plug-in crashes if automated parameter is changed manually

* Adjust output level / HRTF normlization consistent with static binaural decoder
  * Save normalization info in preset file

* Input order widget: only 1st order

* Reload list of available preset files after weights computation

* add colours to buttons

* [FIXED] optional: remove placeholders

* fix retriggering of preset loading when GUI reopens

* rethink accuracy slider range

* related to range: set default accuracy to a higher value (at least 5?)

* [FIXED] remove not needed files from Projucer file exporter

* parameter change blocks plug-in host: maybe add a thread for the parameter transition, showing a GUI to inform the user, MAYBE parallel processing (old parameters will be processed until new ones are ready)


* GenWeights Thread:
  * [FIXED] replace 'busy' by more meaningful message for user in order to not scare him/her
  * add cancel button
