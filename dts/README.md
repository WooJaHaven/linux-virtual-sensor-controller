# Device Tree

`virtual-sensor.dts` is the source description used by the QEMU/guest
integration phase. The driver matches the `portfolio,virtual-industrial-sensor`
compatible string and reads `sample-period-ms` through the generic device
property API.
