ALL_SUBSYSTEMS+=EFTGenReader
subdirs_src_EFTGenReader = src_EFTGenReader_EFTHelperUtilities
subdirs_src += src_EFTGenReader
ALL_PACKAGES += EFTGenReader/EFTHelperUtilities
subdirs_src_EFTGenReader_EFTHelperUtilities := src_EFTGenReader_EFTHelperUtilities_src src_EFTGenReader_EFTHelperUtilities_test
ALL_SUBSYSTEMS+=jerc-application-tutorial
subdirs_src_jerc-application-tutorial = src_jerc-application-tutorial_ApplyOnMiniAOD src_jerc-application-tutorial_ApplyOnNanoAOD src_jerc-application-tutorial_corrlib
subdirs_src += src_jerc-application-tutorial
ALL_PACKAGES += jerc-application-tutorial/ApplyOnMiniAOD
subdirs_src_jerc-application-tutorial_ApplyOnMiniAOD := src_jerc-application-tutorial_ApplyOnMiniAOD_plugins src_jerc-application-tutorial_ApplyOnMiniAOD_python src_jerc-application-tutorial_ApplyOnMiniAOD_src src_jerc-application-tutorial_ApplyOnMiniAOD_test
ifeq ($(strip $(Pyjerc-application-tutorialApplyOnMiniAOD)),)
Pyjerc-application-tutorialApplyOnMiniAOD := self/src/jerc-application-tutorial/ApplyOnMiniAOD/python
src_jerc-application-tutorial_ApplyOnMiniAOD_python_parent := src/jerc-application-tutorial/ApplyOnMiniAOD
ALL_PYTHON_DIRS += $(patsubst src/%,%,src/jerc-application-tutorial/ApplyOnMiniAOD/python)
Pyjerc-application-tutorialApplyOnMiniAOD_files := $(patsubst src/jerc-application-tutorial/ApplyOnMiniAOD/python/%,%,$(wildcard $(foreach dir,src/jerc-application-tutorial/ApplyOnMiniAOD/python ,$(foreach ext,$(SRC_FILES_SUFFIXES),$(dir)/*.$(ext)))))
Pyjerc-application-tutorialApplyOnMiniAOD_LOC_USE := self   
Pyjerc-application-tutorialApplyOnMiniAOD_PACKAGE := self/src/jerc-application-tutorial/ApplyOnMiniAOD/python
ALL_PRODS += Pyjerc-application-tutorialApplyOnMiniAOD
Pyjerc-application-tutorialApplyOnMiniAOD_INIT_FUNC        += $$(eval $$(call PythonProduct,Pyjerc-application-tutorialApplyOnMiniAOD,src/jerc-application-tutorial/ApplyOnMiniAOD/python,src_jerc-application-tutorial_ApplyOnMiniAOD_python))
else
$(eval $(call MultipleWarningMsg,Pyjerc-application-tutorialApplyOnMiniAOD,src/jerc-application-tutorial/ApplyOnMiniAOD/python))
endif
ALL_COMMONRULES += src_jerc-application-tutorial_ApplyOnMiniAOD_python
src_jerc-application-tutorial_ApplyOnMiniAOD_python_INIT_FUNC += $$(eval $$(call CommonProductRules,src_jerc-application-tutorial_ApplyOnMiniAOD_python,src/jerc-application-tutorial/ApplyOnMiniAOD/python,PYTHON))
ALL_PACKAGES += jerc-application-tutorial/ApplyOnNanoAOD
subdirs_src_jerc-application-tutorial_ApplyOnNanoAOD := 
ALL_PACKAGES += jerc-application-tutorial/corrlib
subdirs_src_jerc-application-tutorial_corrlib := src_jerc-application-tutorial_corrlib_src
