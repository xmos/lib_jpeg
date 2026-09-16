// This file relates to internal XMOS infrastructure and should be ignored by external users

@Library('xmos_jenkins_shared_library@v0.54.0') _

getApproval()
pipeline {

    agent none
    environment {
        REPO_NAME = "lib_jpeg"
    }

    parameters {
        string(
            name: 'TOOLS_VERSION_XS',
            defaultValue: '15.3.1',
            description: 'XS XTC tools version'
        )
        string(
            name: 'TOOLS_VERSION_VX',
            defaultValue: '-j --repo arch_vx_slipgate -b master -a XTC 131',
            description: 'VX XTC tools version'
        )
        string(
            name: 'XMOSDOC_VERSION',
            defaultValue: 'v8.1.2',
            description: 'xmosdoc version'
        )
        string(
            name: 'INFR_APPS_VERSION',
            defaultValue: 'v3.6.0',
            description: 'The infr_apps version'
        )
        choice(
            name: 'TEST_LEVEL', choices: ['smoke', 'default', 'extended'],
            description: 'The level of test coverage to run'
        )
    }

    options {
        skipDefaultCheckout()
        timestamps()
        buildDiscarder(xmosDiscardBuildSettings(onlyArtifacts = false))
    }

    stages {
        stage("🏗️ Build and test") {
            parallel {
                stage("Native tests") {
                    when {expression { !env.GH_LABEL_DOC_ONLY.toBoolean() }}
                    agent {label "linux && x86_64"}
                    stages {
                        stage("Setup") {
                            steps {
                                dir(REPO_NAME){
                                    checkoutScmShallow()
                                    dir("tests") {
                                        xcoreBuild(
                                            buildDir: "build_native",
                                            cmakeOpts: "-DBUILD_NATIVE=ON"
                                        )
                                    }
                                }
                            }
                        }
                        stage("Unit test"){
                            steps{
                                dir("${REPO_NAME}/tests") {
                                    sh "./unit/bin/test_unit"
                                }
                            }

                        }

                    }
                    post {cleanup {xcoreCleanSandbox()}}

                } // Native test

                stage("XS3 test") {
                    when {expression { !env.GH_LABEL_DOC_ONLY.toBoolean() }}
                    agent {label "linux && x86_64"}
                    stages {
                        stage("Setup") {
                            steps {
                                dir(REPO_NAME){
                                    checkoutScmShallow()
                                    dir("tests") {
                                        xcoreBuild(
                                            buildDir: "build_xs3",
                                            toolsVersion: params.TOOLS_VERSION_XS,
                                            cmakeOpts: "-DAPP_HW_TARGET=XK-EVK-XU316",
                                        )
                                    }
                                }
                            }
                        }
                        stage("Unit test"){
                            steps{
                                dir("${REPO_NAME}/tests") {
                                    withTools(params.TOOLS_VERSION_XS) {
                                        sh "xsim unit/bin/test_unit.xe"
                                    }
                                }
                            }

                        }

                    }
                    post {cleanup {xcoreCleanSandbox()}}
                }

                stage("VX4 test") {
                    when {expression { !env.GH_LABEL_DOC_ONLY.toBoolean() }}
                    agent {label "linux && x86_64"}
                    stages {
                        stage("Setup") {
                            steps {
                                dir(REPO_NAME){
                                    checkoutScmShallow()
                                    dir("tests") {
                                        xcoreBuild(
                                            buildDir: "build_vx4",
                                            toolsVersion: params.TOOLS_VERSION_VX,
                                            cmakeOpts: "-DAPP_HW_TARGET=XK-EVK-XU416",
                                        )
                                    }
                                }
                            }
                        }
                        stage("Unit test"){
                            steps{
                                dir("${REPO_NAME}/tests") {
                                    withTools(params.TOOLS_VERSION_VX) {
                                        sh "xsim unit/bin/test_unit.xe"
                                    }
                                }
                            }

                        }

                    }
                    post {cleanup {xcoreCleanSandbox()}}
                }
                stage("Docs and lib checks") {
                    agent {
                        label "documentation"
                    }

                    stages {
                        stage("Examples build") {
                            steps {
                                dir(REPO_NAME) {
                                    checkoutScmShallow()
                                    dir("examples") {
                                        xcoreBuild(archiveBins: false)
                                    }
                                }
                            }
                        } // Examples build
                        stage('Repo checks') {
                            steps {
                                warnError("Repo checks failed")
                                {
                                    runRepoChecks("${WORKSPACE}/${REPO_NAME}")
                                }
                            }
                        } // Repo checks

                        stage('Doc build') {
                            steps {
                                dir(REPO_NAME) {
                                    buildDocs()
                                }
                            }
                        } // Doc build

                        stage("Archive lib") {
                            steps {
                                archiveSandbox(REPO_NAME)
                            }
                        } // Archive lib

                    } // stages
                    post {cleanup {xcoreCleanSandbox()}}
                } // Docs and lib checks
            } // Parallel
        } // Stage 'Build and test'

        stage('🚀 Release') {
            when {
                expression { triggerRelease.isReleasable() }
            }
            steps {
                triggerRelease()
            }
        } // Release
    } // stages
} // pipeline

