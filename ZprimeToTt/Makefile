# Compiler & ROOT configuration
CXX        := g++ -m64
LD         := g++ -m64
ROOTCFLAGS := $(shell root-config --cflags)
ROOTGLIBS  := $(shell root-config --glibs)

# External package paths
CMSSW_BASE := /cvmfs/cms.cern.ch/el9_amd64_gcc12/cms/cmssw/CMSSW_15_0_10
BOOST_INC  := /cvmfs/cms.cern.ch/el9_amd64_gcc12/external/boost/1.80.0-fa55cb3940cb89fca310de6848667027/include
FMT_INC    := /cvmfs/cms.cern.ch/el9_amd64_gcc12/external/fmt/10.2.1-e35fd1db5eb3abc8ac0452e8ee427196/include
ONNX_DIR   := /cvmfs/cms.cern.ch/el9_amd64_gcc12/external/onnxruntime/1.20.1-85dcf3ae05a34b48b31a48529d2643ca
EFT_DIR    := /groups/mhildret/rgoldouz/run3Analyses/CMSSW_15_0_10/src/EFTGenReader/EFTHelperUtilities
EFT_LIB    := /groups/mhildret/rgoldouz/run3Analyses/CMSSW_15_0_10/lib/el9_amd64_gcc12
JES_DIR    := /groups/mhildret/rgoldouz/run3Analyses/CMSSW_15_0_10/src/jerc-application-tutorial
REST_DIR   := /groups/mhildret/rgoldouz/run3Analyses/ZprimeToTt/RestFrames

# Include & library flags
INCLUDES := -I./include \
            -I$(REST_DIR)/include \
            -I$(EFT_DIR)/interface \
            -I$(BOOST_INC) \
            -I$(CMSSW_BASE)/src \
            -I$(FMT_INC) \
            -I$(ONNX_DIR)/include \
            -I$(ONNX_DIR)/include/onnxruntime/core/session \
            -I$(JES_DIR)

LIBDIRS  := -L./lib \
            -L$(CMSSW_BASE)/lib/el9_amd64_gcc12 \
            -L$(REST_DIR)/lib \
            -L$(EFT_LIB) \
            -L$(ONNX_DIR)/lib

RPATHS   := -Wl,-rpath,$(ONNX_DIR)/lib \
            -Wl,-rpath,$(REST_DIR)/lib

EXTLIBS  := -lRestFrames \
            -lJetMETCorrectionsModules \
            -lCondFormatsSerialization \
            -lcorrectionlib \
            -lEFTGenReaderEFTHelperUtilities \
            -lboost_serialization \
            -lonnxruntime

GLIBS    := $(ROOTGLIBS) -lMinuit -lMinuit2 -lTreePlayer -lGenVector -lTMVA

CXXFLAGS := -g -fPIC -fno-var-tracking -Wno-deprecated -D_GNU_SOURCE -O2 -MMD -MP $(INCLUDES) $(ROOTCFLAGS)
SOFLAGS  := -O -shared -fPIC
LDFLAGS  :=

# Sources & objects
SRCS := src/GEScaleSyst.cc \
        src/Utils.cc \
        src/RoccoR.cc \
        src/lepton_candidate.cc \
        src/Z_candidate.cc \
        src/jet_candidate.cc \
        src/PU_reWeighting.cc \
        src/sumOfWeights.cc \
        src/sumOfWeightsSignal.cc \
        src/LumiMask.cc \
        src/genLevelAnalysis.cc \
        src/JigsawRecTZFCNC.cc \
        src/JigsawRecTHFCNC.cc \
        src/initiateMyAnalysis.cc \
        src/trigger.cc \
        src/objectSelection.cc \
        src/eventSelection.cc \
        src/topTagSF.cc \
        src/leptonEffAnalysis.cc \
        src/corrections.cc \
        src/MyAnalysis.cc

CORRSRCS := $(JES_DIR)/JecConfigReader.cpp \
            $(JES_DIR)/JecApplication.cpp \
            $(JES_DIR)/JvmConfigReader.cpp \
            $(JES_DIR)/JvmApplication.cpp

OBJS := $(SRCS:.cc=.o) $(CORRSRCS:.cpp=.o)
DEPS := $(OBJS:.o=.d) src/main.d
LIB  := lib/libmain.so
BIN  := bin/RunAll

.PHONY: all lib clean purge deps

# Rules
all: $(LIB) $(BIN)

lib: $(LIB)

$(LIB): $(OBJS)
	@echo "Creating library $(LIB)"
	@mkdir -p lib
	$(LD) $(SOFLAGS) $(LDFLAGS) $(OBJS) $(LIBDIRS) $(RPATHS) $(EXTLIBS) $(GLIBS) -ldl -o $(LIB)
	@echo "$(LIB) successfully compiled!"

$(BIN): src/main.C $(LIB)
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) src/main.C $(LIBDIRS) $(RPATHS) -lmain $(EXTLIBS) $(GLIBS) -ldl -o $@

%.o: %.cc
	$(CXX) $(CXXFLAGS) -c $< -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	$(RM) $(OBJS) $(DEPS) $(LIB) $(BIN)

purge:
	$(RM) $(OBJS) $(DEPS)

deps: $(SRCS)
	makedepend $(INCLUDES) $^

-include $(DEPS)
