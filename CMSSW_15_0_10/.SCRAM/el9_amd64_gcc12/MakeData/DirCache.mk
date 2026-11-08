ifeq ($(strip $(EFTGenReader/EFTHelperUtilities)),)
ALL_COMMONRULES += src_EFTGenReader_EFTHelperUtilities_src
src_EFTGenReader_EFTHelperUtilities_src_parent := EFTGenReader/EFTHelperUtilities
src_EFTGenReader_EFTHelperUtilities_src_INIT_FUNC := $$(eval $$(call CommonProductRules,src_EFTGenReader_EFTHelperUtilities_src,src/EFTGenReader/EFTHelperUtilities/src,LIBRARY))
EFTGenReaderEFTHelperUtilities := self/EFTGenReader/EFTHelperUtilities
EFTGenReader/EFTHelperUtilities := EFTGenReaderEFTHelperUtilities
EFTGenReaderEFTHelperUtilities_files := $(patsubst src/EFTGenReader/EFTHelperUtilities/src/%,%,$(wildcard $(foreach dir,src/EFTGenReader/EFTHelperUtilities/src ,$(foreach ext,$(SRC_FILES_SUFFIXES),$(dir)/*.$(ext)))))
EFTGenReaderEFTHelperUtilities_BuildFile    := $(WORKINGDIR)/cache/bf/src/EFTGenReader/EFTHelperUtilities/BuildFile
EFTGenReaderEFTHelperUtilities_LOC_USE := self   CommonTools/Utils DataFormats/FWLite DataFormats/Math root
EFTGenReaderEFTHelperUtilities_LCGDICTS  := x 
EFTGenReaderEFTHelperUtilities_PRE_INIT_FUNC += $$(eval $$(call LCGDict,EFTGenReaderEFTHelperUtilities,src/EFTGenReader/EFTHelperUtilities/src/classes.h,src/EFTGenReader/EFTHelperUtilities/src/classes_def.xml,$(SCRAMSTORENAME_LIB),$(GENREFLEX_ARGS) $(root_EX_FLAGS_GENREFLEX_FAILES_ON_WARNS)))
EFTGenReaderEFTHelperUtilities_EX_LIB   := EFTGenReaderEFTHelperUtilities
EFTGenReaderEFTHelperUtilities_EX_USE   := $(foreach d,$(EFTGenReaderEFTHelperUtilities_LOC_USE),$(if $($(d)_EX_FLAGS_NO_RECURSIVE_EXPORT),,$d))
EFTGenReaderEFTHelperUtilities_PACKAGE := self/src/EFTGenReader/EFTHelperUtilities/src
ALL_PRODS += EFTGenReaderEFTHelperUtilities
EFTGenReaderEFTHelperUtilities_CLASS := LIBRARY
EFTGenReader/EFTHelperUtilities_forbigobj+=EFTGenReaderEFTHelperUtilities
EFTGenReaderEFTHelperUtilities_INIT_FUNC        += $$(eval $$(call Library,EFTGenReaderEFTHelperUtilities,src/EFTGenReader/EFTHelperUtilities/src,src_EFTGenReader_EFTHelperUtilities_src,$(SCRAMSTORENAME_BIN),,$(SCRAMSTORENAME_LIB),$(SCRAMSTORENAME_LOGS),))
endif
ifeq ($(strip $(jerc-application-tutorial/ApplyOnMiniAOD)),)
ALL_COMMONRULES += src_jerc-application-tutorial_ApplyOnMiniAOD_src
src_jerc-application-tutorial_ApplyOnMiniAOD_src_parent := jerc-application-tutorial/ApplyOnMiniAOD
src_jerc-application-tutorial_ApplyOnMiniAOD_src_INIT_FUNC := $$(eval $$(call CommonProductRules,src_jerc-application-tutorial_ApplyOnMiniAOD_src,src/jerc-application-tutorial/ApplyOnMiniAOD/src,LIBRARY))
jerc-application-tutorialApplyOnMiniAOD := self/jerc-application-tutorial/ApplyOnMiniAOD
jerc-application-tutorial/ApplyOnMiniAOD := jerc-application-tutorialApplyOnMiniAOD
jerc-application-tutorialApplyOnMiniAOD_files := $(patsubst src/jerc-application-tutorial/ApplyOnMiniAOD/src/%,%,$(wildcard $(foreach dir,src/jerc-application-tutorial/ApplyOnMiniAOD/src ,$(foreach ext,$(SRC_FILES_SUFFIXES),$(dir)/*.$(ext)))))
jerc-application-tutorialApplyOnMiniAOD_BuildFile    := $(WORKINGDIR)/cache/bf/src/jerc-application-tutorial/ApplyOnMiniAOD/BuildFile
jerc-application-tutorialApplyOnMiniAOD_LOC_USE := self   FWCore/Framework FWCore/PluginManager FWCore/ParameterSet CommonTools/UtilAlgos DataFormats/PatCandidates boost PhysicsTools/UtilAlgos PhysicsTools/PatAlgos FWCore/ServiceRegistry root correctionlib
jerc-application-tutorialApplyOnMiniAOD_LCGDICTS  := x 
jerc-application-tutorialApplyOnMiniAOD_PRE_INIT_FUNC += $$(eval $$(call LCGDict,jerc-application-tutorialApplyOnMiniAOD,src/jerc-application-tutorial/ApplyOnMiniAOD/src/classes.h,src/jerc-application-tutorial/ApplyOnMiniAOD/src/classes_def.xml,$(SCRAMSTORENAME_LIB),$(GENREFLEX_ARGS) $(root_EX_FLAGS_GENREFLEX_FAILES_ON_WARNS)))
jerc-application-tutorialApplyOnMiniAOD_EX_LIB   := jerc-application-tutorialApplyOnMiniAOD
jerc-application-tutorialApplyOnMiniAOD_EX_USE   := $(foreach d,$(jerc-application-tutorialApplyOnMiniAOD_LOC_USE),$(if $($(d)_EX_FLAGS_NO_RECURSIVE_EXPORT),,$d))
jerc-application-tutorialApplyOnMiniAOD_PACKAGE := self/src/jerc-application-tutorial/ApplyOnMiniAOD/src
ALL_PRODS += jerc-application-tutorialApplyOnMiniAOD
jerc-application-tutorialApplyOnMiniAOD_CLASS := LIBRARY
jerc-application-tutorial/ApplyOnMiniAOD_forbigobj+=jerc-application-tutorialApplyOnMiniAOD
jerc-application-tutorialApplyOnMiniAOD_INIT_FUNC        += $$(eval $$(call Library,jerc-application-tutorialApplyOnMiniAOD,src/jerc-application-tutorial/ApplyOnMiniAOD/src,src_jerc-application-tutorial_ApplyOnMiniAOD_src,$(SCRAMSTORENAME_BIN),,$(SCRAMSTORENAME_LIB),$(SCRAMSTORENAME_LOGS),))
endif
ifeq ($(strip $(jerc-application-tutorialApplyOnMiniAODPlugins)),)
jerc-application-tutorialApplyOnMiniAODPlugins := self/src/jerc-application-tutorial/ApplyOnMiniAOD/plugins
PLUGINS:=yes
jerc-application-tutorialApplyOnMiniAODPlugins_files := $(patsubst src/jerc-application-tutorial/ApplyOnMiniAOD/plugins/%,%,$(foreach file,*.cc,$(eval xfile:=$(wildcard src/jerc-application-tutorial/ApplyOnMiniAOD/plugins/$(file)))$(if $(xfile),$(xfile),$(warning No such file exists: src/jerc-application-tutorial/ApplyOnMiniAOD/plugins/$(file). Please fix src/jerc-application-tutorial/ApplyOnMiniAOD/plugins/BuildFile.))))
jerc-application-tutorialApplyOnMiniAODPlugins_BuildFile    := $(WORKINGDIR)/cache/bf/src/jerc-application-tutorial/ApplyOnMiniAOD/plugins/BuildFile
jerc-application-tutorialApplyOnMiniAODPlugins_LOC_USE := self   FWCore/Framework FWCore/ParameterSet FWCore/ServiceRegistry FWCore/MessageLogger FWCore/Utilities CommonTools/UtilAlgos CommonTools/Utils DataFormats/PatCandidates DataFormats/METReco JetMETCorrections/Objects JetMETCorrections/Modules CondFormats/JetMETObjects CondFormats/DataRecord jerc-application-tutorial/ApplyOnMiniAOD
jerc-application-tutorialApplyOnMiniAODPlugins_PRE_INIT_FUNC += $$(eval $$(call edmPlugin,jerc-application-tutorialApplyOnMiniAODPlugins,jerc-application-tutorialApplyOnMiniAODPlugins,$(SCRAMSTORENAME_LIB),src/jerc-application-tutorial/ApplyOnMiniAOD/plugins))
jerc-application-tutorialApplyOnMiniAODPlugins_PACKAGE := self/src/jerc-application-tutorial/ApplyOnMiniAOD/plugins
ALL_PRODS += jerc-application-tutorialApplyOnMiniAODPlugins
jerc-application-tutorial/ApplyOnMiniAOD_forbigobj+=jerc-application-tutorialApplyOnMiniAODPlugins
jerc-application-tutorialApplyOnMiniAODPlugins_INIT_FUNC        += $$(eval $$(call Library,jerc-application-tutorialApplyOnMiniAODPlugins,src/jerc-application-tutorial/ApplyOnMiniAOD/plugins,src_jerc-application-tutorial_ApplyOnMiniAOD_plugins,$(SCRAMSTORENAME_BIN),,$(SCRAMSTORENAME_LIB),$(SCRAMSTORENAME_LOGS),edm))
jerc-application-tutorialApplyOnMiniAODPlugins_CLASS := LIBRARY
else
$(eval $(call MultipleWarningMsg,jerc-application-tutorialApplyOnMiniAODPlugins,src/jerc-application-tutorial/ApplyOnMiniAOD/plugins))
endif
ALL_COMMONRULES += src_jerc-application-tutorial_ApplyOnMiniAOD_plugins
src_jerc-application-tutorial_ApplyOnMiniAOD_plugins_parent := jerc-application-tutorial/ApplyOnMiniAOD
src_jerc-application-tutorial_ApplyOnMiniAOD_plugins_INIT_FUNC += $$(eval $$(call CommonProductRules,src_jerc-application-tutorial_ApplyOnMiniAOD_plugins,src/jerc-application-tutorial/ApplyOnMiniAOD/plugins,PLUGINS))
