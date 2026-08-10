//to add in the CMakeLists.txt file of ns3 tutorial folder...

//...
build_example(
  NAME myexample
  SOURCE_FILES myexample.cc
  LIBRARIES_TO_LINK
    ${libcore}
    ${libantenna}
    ${libapplications}
    ${libbuildings}
    ${libconfig-store}
    ${libflow-monitor}
    ${libinternet-apps}
    ${libinternet}
    ${libmobility}
    ${libnr}
    ${libpoint-to-point}
    ${libnr}
)
//...