cmake_minimum_required(VERSION 3.23)
project(V0Finder)

find_package(Gaudi REQUIRED)
find_package(k4FWCore REQUIRED)
find_package(EDM4HEP REQUIRED)
find_package(ROOT REQUIRED COMPONENTS Hist)

gaudi_add_module(V0FinderPlugins
  SOURCES
    src/components/V0Finder.cpp
    src/components/TestV0Producer.cpp
  LINK
    Gaudi::GaudiKernel
    k4FWCore::k4FWCore
    EDM4HEP::edm4hep
    ROOT::Hist
)

install(DIRECTORY options DESTINATION share/V0Finder)
