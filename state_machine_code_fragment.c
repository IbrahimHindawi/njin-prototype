void gameUpdateAndRender(GameMemory *memory, GameClocks gameclocks, GameInput *input, GameViewport gameviewport, Log *gamelog) {
    //---------------------------------------------------------------------------------------------------
    // $init
    //---------------------------------------------------------------------------------------------------
    if (!memory->initialized) {
        memory->initialized = true;
        resourceLoad(memory);
        gameStateStaticAllocate(&memory->permanent);
        gamestateStaticInitialize();
        gamestateDynamicAllocate(&memory->permanent);
        gamestateDynamicInitialize();
    }
    //--------------------------------------------------------------------------------------------------- 
    // $gameloop
    //--------------------------------------------------------------------------------------------------- 
    // log("njin::timing::fps = %f", gameclocks.framespersecond);
    // log("njin::timing::fps = %f", 1 / gameclocks.deltatime);
    // log("njin::timing::deltatime = %fs", gameclocks.deltatime);
    // log("njin::timing::fixedtimestep = %fs", gameclocks.fixedtimestep);
    char *param = "Thread started!";
    DWORD thread_id;
    // HANDLE thread_handle = CreateThread(0, 0, threadProc, param, 0, &thread_id);
    // CloseHandle(thread_handle);

    // $camera
    //---------------------------------------------------------------------------------------------------
    proj = glms_perspective(glm_rad(20.f), cast(f32, gameviewport.width) / cast(f32, gameviewport.height), 0.1f, 100.f);
    // proj = glms_ortho(0.f, cast(f32, gameviewport.width), 0.f, cast(f32, gameviewport.height), 0.1f, 100.f);

    //--------------------------------------------------------------------------------------------------- 
    // $input
    //--------------------------------------------------------------------------------------------------- 
    // run only on index zero (which is keyboard)
    dynamic_archetype->gamestate.velocities.data[EntityHero].x = 0.f;
    dynamic_archetype->gamestate.velocities.data[EntityHero].z = 0.f;
    const f32 speed = dynamic_archetype->gamestate.speeds.data[EntityHero];
    // controllerindex[0] is keyboard, 1..4 is controllers
    for (i32 controllerindex = 1; controllerindex < sizeofarray(input->Controllers); ++controllerindex) {
        if (input->Controllers[controllerindex].IsAnalogue && input->Controllers[controllerindex].IsConnected) {
            // attackstimulus[EntityHero] = input->Controllers[controllerindex].RightShoulder.EndedDown;
            vec3s rotated_input = (vec3s){input->Controllers[controllerindex].StickAverage.x, 0.f, input->Controllers[controllerindex].StickAverage.z};
            // log("{%f, %f, %f}", rotated_input.x, rotated_input.y, rotated_input.z);
            rotated_input.z *= -1.f;
            rotated_input = glms_vec3_rotate(rotated_input, glm_rad(45.f), (vec3s){0.f, 1.f, 0.f});
            // dynamic_archetype->gamestate.velocities.data[EntityHero].x = input->Controllers[controllerindex].StickAverage.x * speed;
            // dynamic_archetype->gamestate.velocities.data[EntityHero].z = input->Controllers[controllerindex].StickAverage.z * speed;
            dynamic_archetype->gamestate.velocities.data[EntityHero].x = rotated_input.x * speed * gameclocks.deltatime;
            dynamic_archetype->gamestate.velocities.data[EntityHero].z = rotated_input.z * speed * gameclocks.deltatime;
        }
    }
    // this would have to be remapped to WASD if different buttons are to be used on the controller
    if (input->Controllers[0].Left.EndedDown) {
        dynamic_archetype->gamestate.velocities.data[EntityHero].x = -speed * gameclocks.deltatime;
    }
    if (input->Controllers[0].Right.EndedDown) {
        dynamic_archetype->gamestate.velocities.data[EntityHero].x = speed * gameclocks.deltatime;
    }
    if (input->Controllers[0].Up.EndedDown) {
        dynamic_archetype->gamestate.velocities.data[EntityHero].z = -speed * gameclocks.deltatime;
    }
    if (input->Controllers[0].Down.EndedDown) {
        dynamic_archetype->gamestate.velocities.data[EntityHero].z = speed * gameclocks.deltatime;
    }
    // BUG: fix this to work with controller, maybe switch between kb/ctrlr mode or just make two separate modes that we switch between
    // dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = input->Controllers[0].RightShoulder.EndedDown;

    dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionNone;
    // mouse
    if (input->MouseButtons[mouse_left].EndedDown) {
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionMain;
    }
    if (input->MouseButtons[mouse_right].EndedDown) {
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionPower;
    }
    // keyboard/controller
    if (AllInputControllersKeyBoolTest(RightShoulder)) { // R
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionUltimate;
    } 
    if (AllInputControllersKeyBoolTest(LeftShoulder)) { // Q
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionTrait;
    } 
    if (AllInputControllersKeyBoolTest(A)) { // Space
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionDash;
    } 
    if (AllInputControllersKeyBoolTest(B)) { // LShift
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionDefense;
    } 
    if (AllInputControllersKeyBoolTest(X)) { // LeftClick
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionMain;
    } 
    if (AllInputControllersKeyBoolTest(Y)) { // E
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionSpecial;
    } 
    if (AllInputControllersKeyBoolTest(Back)) {
        gamestateDynamicInitialize();
    }
    if (AllInputControllersKeyAnalogueTest(LeftTrigger)) {
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionInteract;
    }
    if (AllInputControllersKeyAnalogueTest(RightTrigger)) {
    // if (input->Controllers[1].RightTrigger > 0) {
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionPower;
    }
    // log(gamelog, "LeftTrigger = %d\n", input->Controllers[0].LeftTrigger);
    // log(gamelog, "RightTrigger = %d\n", input->Controllers[0].RightTrigger);
    // in case of keyboard input for movement
    if (glms_vec3_norm(dynamic_archetype->gamestate.velocities.data[EntityHero]) > 0.f && 
            (input->Controllers[0].Left.EndedDown || input->Controllers[0].Right.EndedDown || input->Controllers[0].Up.EndedDown || input->Controllers[0].Down.EndedDown)) {
        dynamic_archetype->gamestate.velocities.data[EntityHero] = glms_vec3_rotate(dynamic_archetype->gamestate.velocities.data[EntityHero], glm_rad(45.f), (vec3s){0.f, 1.f, 0.f});
    }
    // log("%f, %f, %f", dynamic_archetype->gamestate.velocities.data[0].x, dynamic_archetype->gamestate.velocities.data[0].y, dynamic_archetype->gamestate.velocities.data[0].z);

    //--------------------------------------------------------------------------------------------------- 
    // $update
    //--------------------------------------------------------------------------------------------------- 
    // ai
    //---------------------------------------------------------------------------------------------------
    //// // result = amplitude * sin(period * (x + phase)) + vertical
    //// f32 period = (2.f * Pi) / 8;
    //// f32 result = sin(gameclocks.timeelapsed * 0.001 * period) * dynamic_archetype->gamestate.speeds.data[EntityEnemy0] * gameclocks.deltatime;
    //// dynamic_archetype->gamestate.velocities.data[EntityEnemy0].x = result;
    //// // printf("result = %f\n", result);
    //// // printf("timeel= %llu\n", gameclocks.timeelapsed);
    //// // printf("EntityHero vel = {%f, %f, %f}\n", dynamic_archetype->gamestate.velocities.data[EntityHero].x, gamestate->velocities.data[EntityHero].y, gamestate->velocities.data[EntityHero].z);
    //// // rot += 0.1f;
    //// static f32 val;
    //// val += 1.0f;
    //// // dynamic_archetype->gamestate.rotations.data[EntityEnemy0].x = glm_rad(val);
    //// // dynamic_archetype->gamestate.rotations.data[EntityEnemy0].y = glm_rad(val);
    //// // dynamic_archetype->gamestate.rotations.data[EntityEnemy0].z = glm_rad(val);
    f32 const aggro_radius = 8.f;
    for (i32 i = 1; i < dynamic_archetype->entity_data.entity_length; ++i) {
        vec3s heropos = dynamic_archetype->gamestate.positions.data[EntityHero];
        vec3s enemypos = dynamic_archetype->gamestate.positions.data[i];
        vec3s tohero = glms_vec3_sub(heropos, enemypos);
        f32 dist = glms_vec3_norm(tohero);
        vec3s dir = glms_vec3_normalize(tohero);
        if (dist < aggro_radius) {
            dynamic_archetype->gamestate.velocities.data[i] = dir;
            if (dist < 2.f) {
                dynamic_archetype->actionstate.actionstimulus.data[i] = ActionMain;
            } else {
                dynamic_archetype->actionstate.actionstimulus.data[i] = ActionNone;
            }
        } else {
            dynamic_archetype->gamestate.velocities.data[i] = (vec3s){0.f};
        }
    }

    // dynamic_archetype->actionstate.actionstimulus.data[EntityEnemy2] = true;

    // $statemachine
    //---------------------------------------------------------------------------------------------------
    // log(gamelog, "attackstimulus[EntityHero] = %d", dynamic_archetype->actionstate.actionstimulus.data[EntityHero]);
    // log(gamelog, "attackinflightbuffer[EntityHero] = %d", dynamic_archetype->actionstate.actioninflight.data[EntityHero]);
    // log(gamelog, "animationtime[EntityHero] = %f", dynamic_archetype->actionstate.animationtime.data[EntityHero]);
    // log(gamelog, "actiontime[EntityHero] = %f", dynamic_archetype->actionstate.actiontime.data[EntityHero]);
    // log(gamelog, "attackactuated[EntityHero] = %d", dynamic_archetype->actionstate.actionactuated.data[EntityHero]);
    // log(gamelog, "animationduration[EntityHero] = %f", dynamic_archetype->actionstate.animationreset.data[EntityHero]);
    // log(gamelog, "animationduration[punch] %f", AnimationDataArray[resource_anim_main].duration);
    // log(gamelog, "animationduration[idle] %f", AnimationDataArray[resource_anim_idle].duration);
    // log(gamelog, "animationduration[shout] %f", animationShout->duration);
    for (int i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        // $statmachineinputs
        f32 const speed = glms_vec3_norm(glms_vec3_normalize(dynamic_archetype->gamestate.velocities.data[i]));
        // log(gamelog, "speed[%d] = %f", i, speed);
        if (speed == 0.f && dynamic_archetype->actionstate.actioninflight.data[i] == ActionNone) {
            dynamic_archetype->actionstate.animstates.data[i] = StateIdle;
            dynamic_archetype->actionstate.actionstates.data[i] = ActionNone;
        }
        if (speed > 0.f && dynamic_archetype->actionstate.actioninflight.data[i] == ActionNone) {
            dynamic_archetype->actionstate.animstates.data[i] = StateRun;
            dynamic_archetype->actionstate.actionstates.data[i] = ActionNone;
        }
        if (dynamic_archetype->actionstate.actionstimulus.data[i] > ActionNone) {
            // dynamic_archetype->actionstate.animstates.data[i] = StateAction;
            // dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
            switch (dynamic_archetype->actionstate.actionstimulus.data[i]) {
                case ActionMain: {
                    if (dynamic_archetype->actionstate.actionmaincooldown.data[i] == 0.f) {
                        dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                        dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                case ActionSpecial: {
                    if (dynamic_archetype->actionstate.actionspecialcooldown.data[i] == 0.f) {
                        dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                        dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                case ActionDefense: {
                    if (dynamic_archetype->actionstate.actiondefensecooldown.data[i] == 0.f) {
                        dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                        dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                case ActionDash: {
                    if (dynamic_archetype->actionstate.actiondashcooldown.data[i] == 0.f) {
                        dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                        dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                case ActionPower: {
                    if (dynamic_archetype->actionstate.actionpowercooldown.data[i] == 0.f) {
                        dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                        dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                case ActionTrait: {
                    if (dynamic_archetype->actionstate.actiontraitcooldown.data[i] == 0.f) {
                        dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                        dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                case ActionInteract: {
                    if (dynamic_archetype->actionstate.actioninteractcooldown.data[i] == 0.f) {
                        dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                        dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                case ActionUltimate: {
                    if (dynamic_archetype->actionstate.actionultimatecooldown.data[i] == 0.f) {
                        dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                        dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                default: {
                } break;
            }
        }
        // $animationstatmachine
        switch (dynamic_archetype->actionstate.animstates.data[i]) {
            case StateIdle: {
                if (dynamic_archetype->actionstate.animstateinitialized.data[i] != StateIdle) {
                    dynamic_archetype->actionstate.animstateinitialized.data[i] = StateIdle;
                    dynamic_archetype->actionstate.animators.data[i].currentanimation = &AnimationDataArray[resource_anim_idle];
                    dynamic_archetype->actionstate.animators.data[i].currentanimationtime = AnimationDataArray[resource_anim_idle].duration;
                }
                dynamic_archetype->actionstate.canmove.data[i] = true;
                dynamic_archetype->actionstate.canrotate.data[i] = true;
                // log("[%d]state:idle          ", i);
            } break;
            case StateRun: {
                if (dynamic_archetype->actionstate.animstateinitialized.data[i] != StateRun) {
                    dynamic_archetype->actionstate.animstateinitialized.data[i] = StateRun;
                    dynamic_archetype->actionstate.animators.data[i].currentanimation = &AnimationDataArray[resource_anim_run];
                    dynamic_archetype->actionstate.animators.data[i].currentanimationtime = AnimationDataArray[resource_anim_run].duration;
                }
                dynamic_archetype->actionstate.canmove.data[i] = true;
                dynamic_archetype->actionstate.canrotate.data[i] = true;
                // log("[%d]state:run           ", i);
           } break;
            case StateAction: {
                if (dynamic_archetype->actionstate.animstateinitialized.data[i] != StateAction) {
                    dynamic_archetype->actionstate.animstateinitialized.data[i] = StateAction;
                    switch (dynamic_archetype->actionstate.actionstimulus.data[i]) {
                        case ActionMain: {
                            if (dynamic_archetype->actionstate.actionmaincooldown.data[i] == 0.f) {
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionMain;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionMain);
                                dynamic_archetype->actionstate.actionmaincooldown.data[i] = gpubuffer_buttons_max_state[ButtonAttack];
                                // note(ibrahim): speed = 0 in case action needs to stop pushing
                                // dynamic_archetype->gamestate.speeds.data[i] = 0.f;
                            }
                            // dynamic_archetype->actionstate.actionstates.data[i] = ActionMain;
                            // actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionMain);
                            // log("[%d]actionstate:actionprimary ", i);
                        } break;
                        case ActionSpecial: {
                            if (dynamic_archetype->actionstate.actionspecialcooldown.data[i] == 0.f) {
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionSpecial;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionSpecial);
                                dynamic_archetype->actionstate.actionspecialcooldown.data[i] = gpubuffer_buttons_max_state[ButtonSpecial];
                            }
                            // dynamic_archetype->actionstate.actionstates.data[i] = ActionSpecial;
                            // actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionSpecial);
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionDefense: {
                            if (dynamic_archetype->actionstate.actiondefensecooldown.data[i] == 0.f) {
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionDefense;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionDefense);
                                dynamic_archetype->actionstate.actiondefensecooldown.data[i] = gpubuffer_buttons_max_state[ButtonDefense];
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionDash: {
                            if (dynamic_archetype->actionstate.actiondashcooldown.data[i] == 0.f) {
                                // printf("I just executed actiondashcooldown!");
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionDash;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionDash);
                                dynamic_archetype->actionstate.actiondashcooldown.data[i] = gpubuffer_buttons_max_state[ButtonDash];
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionPower: {
                            if (dynamic_archetype->actionstate.actionpowercooldown.data[i] == 0.f) {
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionPower;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionPower);
                                dynamic_archetype->actionstate.actionpowercooldown.data[i] = gpubuffer_buttons_max_state[ButtonPower];
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionTrait: {
                            if (dynamic_archetype->actionstate.actiontraitcooldown.data[i] == 0.f) {
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionTrait;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionTrait);
                                dynamic_archetype->actionstate.actiontraitcooldown.data[i] = gpubuffer_buttons_max_state[ButtonTrait];
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionInteract: {
                            if (dynamic_archetype->actionstate.actioninteractcooldown.data[i] == 0.f) {
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionInteract;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionInteract);
                                dynamic_archetype->actionstate.actioninteractcooldown.data[i] = 10.f;
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionUltimate: {
                            if (dynamic_archetype->actionstate.actionultimatecooldown.data[i] == 0.f) {
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionUltimate;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionUltimate);
                                dynamic_archetype->actionstate.actionultimatecooldown.data[i] = gpubuffer_buttons_max_state[ButtonUltimate];
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionNone: {
                            dynamic_archetype->actionstate.actionstates.data[i] = ActionNone;
                            // warning! test this case
                            // dynamic_archetype->actionstate.actionstates.data[i] = ActionNone;
                            // log("[%d]actionstate:actionnone    ", i);
                        } break;
                        default: {
                        } break;
                    }
                }
                dynamic_archetype->actionstate.actioninflight.data[i] = dynamic_archetype->actionstate.actionstates.data[i];
                // log(gamelog, "[%d]state:action        ", i);
            } break;
            default: {
            } break;
        }
    }

    // $advancetimers
    //---------------------------------------------------------------------------------------------------
    // for (int i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
    //     if (dynamic_archetype->actionstate.actioninflight.data[i] > ActionNone) {
    //         dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
    //         dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
    //     }
    // }

    for (int i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        switch (dynamic_archetype->actionstate.actioninflight.data[i]) {
            case ActionNone: {
            } break;
            case ActionMain: {
                // if (dynamic_archetype->actionstate.actionmaincooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionSpecial: {
                // if (dynamic_archetype->actionstate.actionspecialcooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionDefense: {
                // if (dynamic_archetype->actionstate.actiondefensecooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionDash: {
                // if (dynamic_archetype->actionstate.actiondashcooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionPower: {
                // if (dynamic_archetype->actionstate.actionpowercooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionTrait: {
                // if (dynamic_archetype->actionstate.actiontraitcooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionUltimate: {
                // if (dynamic_archetype->actionstate.actionultimatecooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionInteract: {
                // if (dynamic_archetype->actionstate.actioninteractcooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
        }
    }


    log(gamelog, "state:action[%d]        ", dynamic_archetype->actionstate.actionstates.data[0]);
    log(gamelog, "main = %f", dynamic_archetype->actionstate.actionmaincooldown.data[0]);
    log(gamelog, "special = %f", dynamic_archetype->actionstate.actionspecialcooldown.data[0]);
    log(gamelog, "defense = %f", dynamic_archetype->actionstate.actiondefensecooldown.data[0]);
    log(gamelog, "dash = %f", dynamic_archetype->actionstate.actiondashcooldown.data[0]);
    log(gamelog, "power = %f", dynamic_archetype->actionstate.actionpowercooldown.data[0]);
    log(gamelog, "trait = %f", dynamic_archetype->actionstate.actiontraitcooldown.data[0]);
    log(gamelog, "ultimate = %f", dynamic_archetype->actionstate.actionultimatecooldown.data[0]);
    log(gamelog, "interact = %f", dynamic_archetype->actionstate.actioninteractcooldown.data[0]);
    for (int i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        dynamic_archetype->actionstate.actionmaincooldown.data[i]  = glm_clamp(dynamic_archetype->actionstate.actionmaincooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonAttack]);
        dynamic_archetype->actionstate.actionspecialcooldown.data[i] = glm_clamp(dynamic_archetype->actionstate.actionspecialcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonSpecial]);
        dynamic_archetype->actionstate.actiondefensecooldown.data[i] = glm_clamp(dynamic_archetype->actionstate.actiondefensecooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonDefense]);
        dynamic_archetype->actionstate.actiondashcooldown.data[i] = glm_clamp(dynamic_archetype->actionstate.actiondashcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonDash]);
        dynamic_archetype->actionstate.actionpowercooldown.data[i] = glm_clamp(dynamic_archetype->actionstate.actionpowercooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonPower]);
        dynamic_archetype->actionstate.actiontraitcooldown.data[i] = glm_clamp(dynamic_archetype->actionstate.actiontraitcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonTrait]);
        dynamic_archetype->actionstate.actionultimatecooldown.data[i] = glm_clamp(dynamic_archetype->actionstate.actionultimatecooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonUltimate]);
        dynamic_archetype->actionstate.actioninteractcooldown.data[i] = glm_clamp(dynamic_archetype->actionstate.actioninteractcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonInteract]);
    }

    // $damage
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        if (dynamic_archetype->actionstate.actioninflight.data[i] > ActionNone) {
            damageProcessType(&memory->permanent, dynamic_archetype, i, dynamic_archetype->actionstate.actioninflight.data[i]);
        }
    }

    // if (dynamic_archetype->actionstate.actioninflight.data[EntityHero] == ActionMain) {
    //     printf("hero is action main\n");
    //     __debugbreak();
    // }

    // $reset
    //---------------------------------------------------------------------------------------------------
    for (int i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        if (dynamic_archetype->actionstate.animationtime.data[i] >= dynamic_archetype->actionstate.animationreset.data[i]) {
            dynamic_archetype->actionstate.animationtime.data[i] = 0.f;
            dynamic_archetype->actionstate.actioninflight.data[i] = ActionNone;
            dynamic_archetype->actionstate.actiontime.data[i] = 0.f;
            dynamic_archetype->actionstate.actionactuated.data[i] = false;
        }
        if ((dynamic_archetype->actionstate.actiontime.data[i] >= dynamic_archetype->actionstate.actionreset.data[i])) {
            dynamic_archetype->actionstate.actiontime.data[i] = 0.f;
            // dynamic_archetype->actionstate.actionactuated.data[i] = false;
        }
    }
    log(gamelog, "EntityHero: actionstates: %d", dynamic_archetype->actionstate.actionstates.data[EntityHero]);
    log(gamelog, "EntityHero: actionstimulus: %d", dynamic_archetype->actionstate.actionstimulus.data[EntityHero]);
    log(gamelog, "EntityHero: actioninflight: %d", dynamic_archetype->actionstate.actioninflight.data[EntityHero]);
    log(gamelog, "EntityHero: actionactuated: %d", dynamic_archetype->actionstate.actionactuated.data[EntityHero]);
    log(gamelog, "EntityHero: animationtime: %f", dynamic_archetype->actionstate.animationtime.data[EntityHero]);
    log(gamelog, "EntityHero: animationreset: %f", dynamic_archetype->actionstate.animationreset.data[EntityHero]);
    log(gamelog, "EntityHero: actiontime: %f", dynamic_archetype->actionstate.actiontime.data[EntityHero]);
    log(gamelog, "EntityHero: actionreset: %f", dynamic_archetype->actionstate.actionreset.data[EntityHero]);
    log(gamelog, "EntityHero: currentanimationtime: %f", dynamic_archetype->actionstate.animators.data[EntityHero].currentanimationtime);

    // $death
    //---------------------------------------------------------------------------------------------------
    // log("health[EntityHero] = %f", dynamic_archetype->attribstate.health.data[EntityHero]);
    // log("health[EntityEnemy0] = %f", dynamic_archetype->attribstate.health.data[1]);
    // log("health[EntityEnemy1] = %f", dynamic_archetype->attribstate.health.data[2]);
    // log("health[EntityEnemy2] = %f", dynamic_archetype->attribstate.health.data[3]);
    for (int i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        // printf("health[%d] = %f\n", i, dynamic_archetype->attribstate.health.data[i]);
        if (dynamic_archetype->attribstate.health.data[i] == 0.f) {
            dynamic_archetype->gamestate.positions.data[i] = (vec3s){1000.f, 1000.f, 1000.f};
        }
    }

    // $integration
    //---------------------------------------------------------------------------------------------------
    for (int i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        if (dynamic_archetype->actionstate.canmove.data[i]) {
            dynamic_archetype->gamestate.velocities.data[i] = glms_vec3_normalize(dynamic_archetype->gamestate.velocities.data[i]);
            // printf("delta = %f\n", gameclocks.deltatime);
            // printf("speed = %f\n", dynamic_archetype->gamestate.speeds.data[i]);
            // printf("speed x delta = %f\n", dynamic_archetype->gamestate.speeds.data[i] * gameclocks.deltatime);
            dynamic_archetype->gamestate.velocities.data[i] = glms_vec3_scale(dynamic_archetype->gamestate.velocities.data[i], dynamic_archetype->gamestate.speeds.data[i] * gameclocks.deltatime);
            dynamic_archetype->gamestate.positions.data[i] = glms_vec3_add(dynamic_archetype->gamestate.positions.data[i], dynamic_archetype->gamestate.velocities.data[i]);
        }
        if (dynamic_archetype->actionstate.canrotate.data[i]) {
            gameStateSetAngleToVelocity(&dynamic_archetype->gamestate, i);
        }
        if (dynamic_archetype->actionstate.actioninflight.data[i] == ActionDash) {
        }
    }

    // log(gamelog, "EntityHero velocity = %f, %f, %f", dynamic_archetype->gamestate.velocities.data[EntityHero].x, dynamic_archetype->gamestate.velocities.data[EntityHero].y, dynamic_archetype->gamestate.velocities.data[EntityHero].z);
    // log(gamelog, "EntityHero rotation = %f, %f, %f", dynamic_archetype->gamestate.rotations.data[EntityHero].x, dynamic_archetype->gamestate.rotations.data[EntityHero].y, dynamic_archetype->gamestate.rotations.data[EntityHero].z);
    if (dynamic_archetype->actionstate.actionstates.data[EntityHero] == ActionDash) {
        vec3s dashdirection = (vec3s){0.f, 0.f, 1.f};
        dashdirection = glms_vec3_rotate(dashdirection, dynamic_archetype->gamestate.rotations.data[EntityHero].y, (vec3s){0.f, 1.f, 0.f});
        dashdirection = glms_vec3_normalize(dashdirection);
        dashdirection = glms_vec3_scale(dashdirection, gameclocks.deltatime * 10.f);
        dynamic_archetype->gamestate.positions.data[EntityHero] = glms_vec3_add(dynamic_archetype->gamestate.positions.data[EntityHero], dashdirection);
    }
    if (dynamic_archetype->actionstate.actionstates.data[EntityHero] == ActionSpecial) {
        vec3s dashdirection = (vec3s){0.f, 0.f, 1.f};
        dashdirection = glms_vec3_rotate(dashdirection, dynamic_archetype->gamestate.rotations.data[EntityHero].y, (vec3s){0.f, 1.f, 0.f});
        dashdirection = glms_vec3_normalize(dashdirection);
        dashdirection = glms_vec3_scale(dashdirection, gameclocks.deltatime * 10.f);
        dynamic_archetype->gamestate.positions.data[EntityHero] = glms_vec3_add(dynamic_archetype->gamestate.positions.data[EntityHero], dashdirection);
    }
    // dynamic_archetype->gamestate.rotations.data[EntityHero].y;

    // for (int i = 0; i < static_archetype->entity_data.entity_length; ++i) {
    //     static_archetype->gamestate.velocities.data[i] = glms_vec3_normalize(static_archetype->gamestate.velocities.data[i]);
    //     static_archetype->gamestate.velocities.data[i] = glms_vec3_scale(static_archetype->gamestate.velocities.data[i], static_archetype->gamestate.speeds.data[i] * gameclocks.deltatime);
    //     static_archetype->gamestate.positions.data[i] = glms_vec3_add(static_archetype->gamestate.positions.data[i], static_archetype->gamestate.velocities.data[i]);
    // }
