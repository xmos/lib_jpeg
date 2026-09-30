// This file relates to internal XMOS infrastructure and should be ignored by external users

@Library('xmos_jenkins_shared_library@v0.54.0') _

getApproval()

def configFor(target) {
    def configs = [
        native: [
            tools:     params.TOOLS_VERSION_XS,
            cmakeOpts: '-DBUILD_NATIVE=ON',
            runBin:    { bin -> "./${bin}" },
        ],
        xs3: [
            tools:     params.TOOLS_VERSION_XS,
            cmakeOpts: '-DAPP_HW_TARGET=XK-EVK-XU316',
            runBin:    { bin -> "xsim ${bin}.xe" },
        ],
        vx4: [
            tools:     params.TOOLS_VERSION_VX,
            cmakeOpts: '-DAPP_HW_TARGET=XK-EVK-XU416',
            runBin:    { bin -> "xsim ${bin}.xe" },
        ],
    ]

    return configs[target]
}

def buildAndTest(target) {
    try {
        conf = configFor(target)
        dir(env.REPO_NAME) {
            stage('Checkout') { checkoutScmShallow() }

            stage('Build Examples') {
                dir("examples") {
                    xcoreBuild(
                        buildDir:       "build_${target}",
                        toolsVersion:   conf.tools,
                        cmakeOpts:      conf.cmakeOpts,
                    )
                }
            } // stage('Build Examples')

            stage('Tests') {
                dir("tests") {
                    xcoreBuild(
                        buildDir:       "build_${target}",
                        toolsVersion:   conf.tools,
                        cmakeOpts:      conf.cmakeOpts,
                    )
                    // Run the test binary with conf.tools
                    withTools( conf.tools ) { sh( script: conf.runBin("unit/bin/test_unit") ) }
                }
            } // stage('Tests')
        }
    } // try

    finally {
        xcoreCleanSandbox()
    } // finally

} // buildAndTest(target)

def repoChecksAndDocs() {
    try {
        dir(env.REPO_NAME) {
            stage('Checkout') { checkoutScmShallow() }

            stage('Repo Checks') {
                warnError("Repo checks failed") { runRepoChecks("${env.WORKSPACE}/${env.REPO_NAME}") }
            } // stage('Repo Checks')

            stage('Build Docs') { buildDocs() }

            stage('Archive') { archiveSandbox(env.REPO_NAME) }
        }
    } // try

    finally {
        xcoreCleanSandbox()
    } // finally

} // repoChecksAndDocs()

pipeline {
    agent none

    environment {
        REPO_NAME = "lib_jpeg"
    } // environment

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
    } // parameters

    options {
        skipDefaultCheckout()
        timestamps()
        buildDiscarder(xmosDiscardBuildSettings(onlyArtifacts = false))
    } // options

    stages {
        stage("🏗️ Build and test") {
            steps {
                script {
                    parallel(
                        Native: { node('linux && x86_64')   { buildAndTest('native') } },
                        XS3:    { node('linux && x86_64')   { buildAndTest('xs3') } },
                        VX4:    { node('linux && x86_64')   { buildAndTest('vx4') } },
                        Docs:   { node('documentation')     { repoChecksAndDocs() } }
                    )
                }
            }
        }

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