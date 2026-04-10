function main_mpsoc_de_chebyshev_only()
% =========================================================================
%  MATLAB–MPSoC COMPARABLE OPTIMIZATION STUDY
%  Output directory structure identical to FPGA results
%  Pop sizes: 20, 30, 40, 50, 100
%  Functions: 1..8 (Sphere → Ackley)
%  Runs: 10
% =========================================================================

clc; clear; close all;

%% ------------------------------------------------------------------------
%  Global experiment config
% -------------------------------------------------------------------------
D            = 30;
pop_sizes    = [20 30 40 50 100];
numFuncs     = 8;
runs         = 10;
iter_max     = 1000;
fhd          = @mpsoc_funcs;

%% ------------------------------------------------------------------------
%  Benchmark timing baseline (same as FPGA)
% -------------------------------------------------------------------------
tic;
x = 0.55;
for i = 1:1e6
    x = sqrt(exp(log((x + x)/2)^2)) / (x + 2);
end
T0 = toc;

%% ------------------------------------------------------------------------
%  Root output directory
% -------------------------------------------------------------------------
timestamp   = datestr(now,'yyyymmdd_HHMMSS');
root_dir    = ['results_mpsoc_' timestamp];
mkdir(root_dir);

fprintf('\n📁 MATLAB results saved under: %s\n', root_dir);

%% ========================================================================
%  MAIN LOOP — over population sizes
% ========================================================================
for p = 1:length(pop_sizes)

    pop_size = pop_sizes(p);
    pop_dir = fullfile(root_dir, sprintf('pop_%d', pop_size));
    mkdir(pop_dir);

    fprintf('\n==============================================\n');
    fprintf(' ▶ Population size: %d\n', pop_size);
    fprintf('==============================================\n');

    %% Loop over functions
    for func_id = 1:numFuncs

        [Xmin, Xmax] = get_bounds(func_id);
        func_name = get_func_name(func_id);
        func_folder_name = lower(strrep(func_name, ' ', '_'));
        func_dir = fullfile(pop_dir, func_folder_name);
        mkdir(func_dir);

        fprintf('\n  ▶ Function %d (%s)\n', func_id, func_name);

        %% Run multiple trials
        for r = 1:runs
            fprintf('     ➤ Run %d/%d\n', r, runs);

            run_dir = fullfile(func_dir, sprintf('run_%d', r));
            mkdir(run_dir);

            %% ================
            %  Run DE Chebyshev Chaotic ONLY (to match FPGA)
            % =================
            tic;
            [gbest, gbestval] = DE_chebyshev_chaotic_func( ...
                fhd, D, pop_size, iter_max, Xmin, Xmax, func_id);
            elapsed = toc;
            norm_time = elapsed / T0;

            %% Load saved data
            load('DE_chebyshev_chaotic.mat', ...
                'value_DE_chebyshev_chaotic', 'chaotic_seq');

            best_cost = value_DE_chebyshev_chaotic(:);
            best_vector = gbest.Position(:);
            final_cost = gbestval;

            %% -------------------------------------------------------------
            %  SAVE FPGA-COMPATIBLE CSV FILES
            %% -------------------------------------------------------------

            % CHAOS SEQUENCE
            chaos_csv = fullfile(run_dir, 'chaos_sequence.csv');
            fid = fopen(chaos_csv,'w');
            fprintf(fid, "index,value\n");
            for i = 1:length(chaotic_seq)
                fprintf(fid, "%d,%f\n", i-1, chaotic_seq(i));
            end
            fclose(fid);

            % BEST COST TRAJECTORY
            best_cost_csv = fullfile(run_dir, 'best_cost.csv');
            fid = fopen(best_cost_csv,'w');
            fprintf(fid, "index,tag,gen,value\n");
            for i = 1:length(best_cost)
                fprintf(fid, "%d,best_cost,%d,%e\n", ...
                        i-1, i-1, best_cost(i));
            end
            fclose(fid);

            % BEST VECTOR
            best_vector_csv = fullfile(run_dir,'best_vector.csv');
            fid = fopen(best_vector_csv,'w');
            fprintf(fid,"index,tag,gen,value\n");
            for i = 1:length(best_vector)
                fprintf(fid,"%d,best_vector,%d,%e\n", ...
                        i-1, iter_max, best_vector(i));
            end
            fclose(fid);

            % FINAL COST
            final_cost_csv = fullfile(run_dir,'final_cost.csv');
            fid = fopen(final_cost_csv,'w');
            fprintf(fid,"index,tag,gen,value\n");
            fprintf(fid,"0,final_cost,%d,%e\n", iter_max, final_cost);
            fclose(fid);

            % LOG FILE
            logtxt = fullfile(run_dir,'log.txt');
            fid = fopen(logtxt,'w');
            fprintf(fid, "Function: %s\nRun: %d\n", func_name, r);
            fprintf(fid, "num_dimensions: %d\n", D);
            fprintf(fid, "population_size: %d\n", pop_size);
            fprintf(fid, "max_generations: %d\n", iter_max);
            fprintf(fid, "beta_min: 0.2\nbeta_max: 0.8\npcr: 0.2\n");
            fprintf(fid, "cycles: N/A\n");
            fprintf(fid, "Time (Seconds): %.10f\n", elapsed);
            fprintf(fid, "norm_time: %.10f\n", norm_time);
            fclose(fid);

        end % run loop
    end % func loop
end % pop loop

fprintf('\n🎉 MATLAB MPSoC-style data generation complete!\n');
fprintf('📁 Data stored in: %s\n', root_dir);

end % function main_mpsoc()

%% ========================================================================
% Helper: Human-readable function names
% ========================================================================
function name = get_func_name(id)
names = {
    'sphere'
    'schwefel_1_2'
    'schwefel_2_21'
    'schwefel_2_22'
    'rosenbrock'
    'dixon_price'
    'rastrigin'
    'ackley'
};
name = names{id};
end
