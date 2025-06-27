##############################
lib_template: Template library
##############################

***********
Inroduction
***********

Introduction

*********
Section 2
*********

section 2 text

Sub-section 1
=============

sub-section 1 text

********
Examples
********

Building
========

The following section assumes that the `XMOS XTC tools <https://www.xmos.com/software-tools/>`_ has
been downloaded and installed (see `README` for required version).

Installation instructions can be found `here <https://xmos.com/xtc-install-guide>`_. Particular
attention should be paid to the section `Installation of required third-party tools
<https://www.xmos.com/documentation/XM-014363-PC-10/html/installation/install-configure/install-tools/install_prerequisites.html>`_.

The application uses the `XMOS` build and dependency system, `xcommon-cmake <https://www.xmos.com/file/xcommon-cmake-documentation/?version=latest>`_. `xcommon-cmake`
is bundled with the `XMOS` XTC tools.

To configure the build, run the following from an XTC command prompt:

.. code-block:: console

  cd examples
  cd app_template
  cmake -G "Unix Makefiles" -B build

Any missing dependencies will be downloaded by the build system at this configure step.

Finally, the application binaries can be built using ``xmake``:

.. code-block:: console

  xmake -j -C build

Running
=======

To run the application return to the ``/examples/app_template`` directory and run the following
command:

.. code-block:: console

  xrun --xscope bin/app_template.xe

As application runs and prints "Hello world!" to the console.

*************
API Reference
*************

doxygen documentation



