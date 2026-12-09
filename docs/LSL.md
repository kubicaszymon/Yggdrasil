https://www.youtube.com/watch?v=Y1at7yrcFW0
	
Low level technology for exchange of time series between programs and computers.
![[Pasted image 20261113231842.png]]

Generally principle is simple - on each device that is connected to the same IP network we could create "LSL outlet", put data inside and on the other device we can find this outlet and get that data from it. 

"The lab streaming layer comes with a built-in synchronized time facility for all recorded data which is designed to achieve sub-millisecond accuracy on a local network of computers."

Time synchronization: 
https://labstreaminglayer.readthedocs.io/info/time_synchronization.html
https://labstreaminglayer.readthedocs.io/projects/liblsl/internals/time_sync.html

Synchronization of time between outlet and inlet happens on different port, by default per 2 seconds using UDP packets:
![[Untitled Diagram.drawio.png]]
T0 - local clock time of host when packet was sent
T1 - local clock time of device when packet was received BEFORE parsing it
T2 - time when packet was sent back to host
T3 - time when host received the device's response
This is an example of situation when between HOST and DEVICE we have a time drift. From the picture above we can see that processing the packet on device lasts 2 time units.
Conversely we see that from device, packet was sent at time 106 but received at time 104 - it means we have time drift that needs to be corrected.

We can computer RTT (round-trip time) minus outlet's processing time:
RTT = (t3-t0) - (t2-t1) = (104-100)-(106-104) = 2
So we know right now that time for packet transfer was 2 seconds (1s in each direction)

We also can computer offset (outlet clock minus inlet clock):
offset = ((t1-t0) + (t2-t3)) / 2 = ((104-100) + (106-104)) / 2 = (4 + 2) / 2 = 3
Right now we get information that device is 3 seconds fast and we can make corrections for device data timestamps.


**PROBLEM:** LSL takes time from the outlet device UNIX time to order stream into common timeline. It does not care about amplifier internal time and that can differ and make huge difference.
OFFLINE SOLUTION:
,,The next most straightforward solution is to create a map between LSL time and the _other_ clock, and this is probably most easily done in software by creating a simple LSL integration for that other clock. In this application, the _other_ clock and the LSL clock are read at approximately the same time (i.e., one line of code after the other) and the time of the other clock is sent as the data payload and the coincident LSL clock is sent as the time stamp in the call to `push_sample`. Subsequent offline analysis can load these clock-LSL pairs and create a mapping between the two. The most common mapping would be via a linear regression and that is probably sufficient in most cases (i.e., where the clock drift is consistent). Piecewise or moving-window mappings will be more accurate but also slower to calculate."

And generally that should be it for now. Offline synchronization is enough for current requirements. In the future when we'd need online synchronization (for seizure/onset recognition etc) we have to consider different ways of synchronization. For example (from the LSL documentation page) to the above software solution we could use moving-windows mapping or exponential decay mapping to synchronize it at the most real-time as it is possible. 




