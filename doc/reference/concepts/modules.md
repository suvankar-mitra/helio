# Modules

`import math;` exposes the standard math API. A local import loads a
file-relative `.hlo` module and exposes its `pub` declarations through a
basename namespace. Imports are recursive but acyclic; there is no package
manager, runtime loader, or module initialization phase.
