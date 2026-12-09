Program that runs on Raspberry Pi Zero 2W and communicates directly from Amplifier. 
Uses [[libperun32]] to get information from Amplifier.

Controlled by [[perun32-agent]].

Read configuration written by [[perun32-agent]] to get information about configuration, alt settings and what to stream.

Creates [[LSL]] outlet.

Main stack: C++.

-------------------
**[[LSL]] SYNCHRONIZATION IDEA:**
Natively lsl check the monotonic clock of device to put samples on its own timeline. We could instead of monotonic clock provide our own timestamp to push samples - it will be the amplifier timestamp of each sample that we will just get from [[libperun32]] getsample interface.
There we have a problem because automatic synchronization in LSL will ask for monotonic clock of the device so for the PI clock to synchronize data but each sample is already stamps by different clock - amplifier one. This will result in bad synchronization.

What we can do is to push that timestamp value when we push sample, that will properly synchronize, when added PI clock offset to it.

We could just use device (PI) time without even consider amp time because the time in this situation is relative. The problem that occurs here is that asking for amp data, we get 450b of information so more than 1 sample. Then each sample within this pull will have hte same time which is not correct.  Amplifier time provide us ideal spacing between each sample so we need to use that aswell.

IDEA:
At the start of measurement we save pi0 and amp0, respectively device current time and amplifier current time that are both near identical.
To each sample that is pushed to LSL outlet we put timestamp: pi0 + (amp_current - amp0).
By that, we have a device time base that will match to the UDP synchronization mechanism and at the same time we have a proper spacing between samples that comes from the amplifier time.

PROBLEM:
There is still problem between amp and device time drift that can occur because each resonator has some ppm value (for example 20ppm means that each day time can be shifter ~1.6s). Possible solution could be to refresh such amp0 and pi0 from time to time.

------------
